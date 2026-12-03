import 'dart:convert';
import 'dart:io';

import 'package:flutter/foundation.dart';
import 'package:path_provider/path_provider.dart';

import '../api/api_client.dart';
import '../api/models.dart';

/// Where the phone keeps the history (longer than the pot's ring buffer).
abstract class HistoryStorage {
  Future<String?> read();
  Future<void> write(String json);
}

/// JSON file in the app documents directory, one per pot address.
class FileHistoryStorage implements HistoryStorage {
  FileHistoryStorage(this.host);
  final String host;

  Future<File> _file() async {
    final dir = await getApplicationDocumentsDirectory();
    final safe = host.replaceAll(RegExp('[^A-Za-z0-9._-]'), '_');
    return File('${dir.path}/history_$safe.json');
  }

  @override
  Future<String?> read() async {
    final f = await _file();
    return await f.exists() ? f.readAsString() : null;
  }

  @override
  Future<void> write(String json) async =>
      (await _file()).writeAsString(json, flush: true);
}

/// Fetches new records page by page (since the last known seq), merges without duplicates,
/// detects a reset pot (its newest seq is lower than ours) and keeps at most [maxRecords]
/// (default ≈ 140 days at one record per 10 minutes).
class HistoryRepository extends ChangeNotifier {
  HistoryRepository(
    this._api,
    this._storage, {
    this.maxRecords = 20000,
    this.pageSize = 100,
  });

  final ApiClient _api;
  final HistoryStorage _storage;
  final int maxRecords;
  final int pageSize;

  List<HistoryRecord> records = const [];
  DateTime? lastSync;
  ApiErrorKind? lastError;
  bool _loaded = false;
  bool _syncing = false;

  int get lastSeq => records.isEmpty ? 0 : records.last.seq;

  Future<void> load() async {
    if (_loaded) return;
    _loaded = true;
    try {
      final raw = await _storage.read();
      if (raw != null) {
        final list = jsonDecode(raw) as List<dynamic>;
        records = [
          for (final r in list)
            HistoryRecord.fromJson(r as Map<String, dynamic>),
        ];
      }
    } on Object {
      records = const []; // damaged cache: start over
    }
    notifyListeners();
  }

  /// Returns the number of new records.
  Future<int> sync() async {
    if (_syncing) return 0;
    _syncing = true;
    lastError = null;
    var added = 0;
    try {
      await load();
      final merged = {for (final r in records) r.seq: r};
      var since = lastSeq;
      for (var guard = 0; guard < 1000; guard++) {
        final page = await _api.getHistory(since: since, limit: pageSize);
        if (page.newest < since) {
          // The pot's history was erased (new board or flash reset): start over.
          merged.clear();
          since = 0;
          continue;
        }
        for (final r in page.records) {
          if (merged.putIfAbsent(r.seq, () => r) == r) added++;
        }
        if (!page.more || page.records.isEmpty) break;
        since = page.next;
      }
      final sorted = merged.values.toList()
        ..sort((a, b) => a.seq.compareTo(b.seq));
      records = sorted.length > maxRecords
          ? sorted.sublist(sorted.length - maxRecords)
          : sorted;
      lastSync = DateTime.now();
      if (added > 0) {
        await _storage.write(jsonEncode([for (final r in records) r.toJson()]));
      }
    } on ApiException catch (e) {
      lastError = e.kind;
    } finally {
      _syncing = false;
      notifyListeners();
    }
    return added;
  }
}

/// Records with a known time (ts > 0) within [range] before the newest one, from the newest
/// continuous timeline only.
List<HistoryRecord> chartWindow(List<HistoryRecord> records, Duration range) {
  final known = records.where((r) => r.ts > 0).toList();
  if (known.isEmpty) return const [];
  final start = known.last.ts - range.inSeconds;
  // Walk back from the newest record while time keeps falling: a jump forward in this walk
  // (backwards in seq order) means a restart or a sim/real switch started a new timeline.
  var first = known.length - 1;
  while (first > 0 &&
      known[first - 1].ts < known[first].ts &&
      known[first - 1].ts >= start) {
    first--;
  }
  return known.sublist(first);
}

/// 0 % at the dry point, 100 % at the wet point; null for "no measurement".
int? moisturePercent(int mv, {required int dry, required int wet}) {
  if (mv < 0 || dry <= wet) return null;
  if (mv >= dry) return 0;
  if (mv <= wet) return 100;
  return ((dry - mv) * 100 / (dry - wet)).round();
}
