import 'dart:convert';

import 'package:autopot/api/models.dart';
import 'package:autopot/history/history_page.dart';
import 'package:autopot/history/history_repository.dart';
import 'package:autopot/l10n/app_localizations.dart';
import 'package:autopot/ui/theme.dart';
import 'package:flutter/material.dart';
import 'package:flutter_test/flutter_test.dart';
import 'package:http/http.dart' as http;
import 'package:http/testing.dart';
import 'package:autopot/api/api_client.dart';
import 'package:mocktail/mocktail.dart';

import '../support/api_fakes.dart';

class MemoryStorage implements HistoryStorage {
  String? data;
  int writes = 0;
  @override
  Future<String?> read() async => data;
  @override
  Future<void> write(String json) async {
    data = json;
    writes++;
  }
}

HistoryRecord rec(
  int seq, {
  int ts = 0,
  int mv = 2000,
  int pumped = 0,
  bool dark = false,
}) => HistoryRecord(
  seq: seq,
  ts: ts == 0 ? 1794168000 + seq * 600 : ts,
  moistureMv: mv,
  lightMv: dark ? 50 : 2200,
  pumpedMl: pumped,
  dark: dark,
  pump: pumped > 0,
  tankEmpty: false,
  moistureFault: false,
  lightFault: false,
);

HistoryPageData page(
  List<HistoryRecord> records, {
  bool more = false,
  int? newest,
}) => HistoryPageData(
  records: records,
  next: records.isEmpty ? 0 : records.last.seq,
  more: more,
  newest: newest ?? (records.isEmpty ? 0 : records.last.seq),
);

void main() {
  setUpAll(registerApiFallbacks);

  test('client parses the history fixture', () async {
    final api = ApiClient(
      Uri.parse('http://autopot.local'),
      MockClient((r) async {
        expect(r.url.path, '/api/v1/history');
        expect(r.url.queryParameters, {'since': '40', 'limit': '2'});
        return http.Response(jsonEncode(fixtureJson('history.json')), 200);
      }),
    );
    final p = await api.getHistory(since: 40, limit: 2);
    expect(p.records.length, 2);
    expect(p.records[1].seq, 42);
    expect(p.records[1].pumpedMl, 50);
    expect(p.records[1].dark, isTrue);
    expect(p.more, isTrue);
    expect(p.newest, 57);
  });

  group('repository', () {
    late MockApiClient api;
    late MemoryStorage storage;

    setUp(() {
      api = MockApiClient();
      storage = MemoryStorage();
    });

    test('syncs all pages and stores them', () async {
      when(
        () => api.getHistory(since: 0, limit: any(named: 'limit')),
      ).thenAnswer((_) async => page([rec(1), rec(2)], more: true, newest: 3));
      when(() => api.getHistory(since: 2, limit: any(named: 'limit')))
          .thenAnswer((_) async => page([rec(3)]));
      final repo = HistoryRepository(api, storage);
      await repo.load();
      final added = await repo.sync();
      expect(added, 3);
      expect(repo.records.map((r) => r.seq), [1, 2, 3]);
      expect(storage.writes, 1);
    });

    test('continues from the last known seq and ignores duplicates', () async {
      storage.data = jsonEncode([rec(1).toJson(), rec(2).toJson()]);
      when(() => api.getHistory(since: 2, limit: any(named: 'limit')))
          .thenAnswer((_) async => page([rec(2), rec(3)]));
      final repo = HistoryRepository(api, storage);
      await repo.load();
      expect(await repo.sync(), 1);
      expect(repo.records.map((r) => r.seq), [1, 2, 3]);
    });

    test('a pot with a lower newest seq was reset: start over', () async {
      storage.data = jsonEncode([
        for (var i = 1; i <= 50; i++) rec(i).toJson(),
      ]);
      when(() => api.getHistory(since: 50, limit: any(named: 'limit')))
          .thenAnswer((_) async => page(const [], newest: 4));
      when(() => api.getHistory(since: 0, limit: any(named: 'limit')))
          .thenAnswer((_) async => page([rec(1), rec(2), rec(3), rec(4)]));
      final repo = HistoryRepository(api, storage);
      await repo.load();
      await repo.sync();
      expect(repo.records.map((r) => r.seq), [1, 2, 3, 4]);
    });

    test('keeps at most maxRecords, dropping the oldest', () async {
      when(
        () => api.getHistory(since: 0, limit: any(named: 'limit')),
      ).thenAnswer((_) async => page([for (var i = 1; i <= 10; i++) rec(i)]));
      final repo = HistoryRepository(api, storage, maxRecords: 6);
      await repo.load();
      await repo.sync();
      expect(repo.records.first.seq, 5);
      expect(repo.records.length, 6);
    });

    test('offline sync keeps the cached data', () async {
      storage.data = jsonEncode([rec(1).toJson()]);
      when(() => api.getHistory(since: 1, limit: any(named: 'limit')))
          .thenThrow(const ApiException(ApiErrorKind.offline));
      final repo = HistoryRepository(api, storage);
      await repo.load();
      expect(await repo.sync(), 0);
      expect(repo.records.length, 1);
      expect(repo.lastError, ApiErrorKind.offline);
    });
  });

  group('chart data', () {
    test('only records with a known time inside the range', () {
      final now = 1794168000 + 200 * 600;
      final records = [rec(1, ts: 0), for (var i = 2; i <= 200; i++) rec(i)];
      final day = chartWindow(records, const Duration(hours: 24));
      expect(day.first.ts, greaterThanOrEqualTo(now - 24 * 3600));
      expect(day.every((r) => r.ts > 0), isTrue);
      expect(day.last.seq, 200);
    });

    test('a timeline that jumps back (restart, mode switch) shows only the newest part', () {
      // seq 1..50 ran time-lapsed far ahead; after a restart the clock restarts
      // 2 days earlier and seq 51..80 continue from there.
      final ahead = [
        for (var i = 1; i <= 50; i++) rec(i, ts: 1794300000 + i * 600),
      ];
      final after = [
        for (var i = 51; i <= 80; i++) rec(i, ts: 1794100000 + i * 600),
      ];
      final day = chartWindow([...ahead, ...after], const Duration(hours: 24));
      expect(day.map((r) => r.seq), [for (var i = 51; i <= 80; i++) i]);
      for (var i = 1; i < day.length; i++) {
        expect(day[i].ts, greaterThan(day[i - 1].ts));
      }
    });

    test('moisture percent from the calibration', () {
      expect(moisturePercent(1900, dry: 2600, wet: 1200), 50);
      expect(moisturePercent(3000, dry: 2600, wet: 1200), 0);
      expect(moisturePercent(1000, dry: 2600, wet: 1200), 100);
      expect(moisturePercent(-1, dry: 2600, wet: 1200), isNull);
    });
  });

  testWidgets('history page shows the chart and the watering count', (
    tester,
  ) async {
    final api = MockApiClient();
    when(
      () => api.getHistory(
        since: any(named: 'since'),
        limit: any(named: 'limit'),
      ),
    ).thenAnswer(
      (_) async => page([
        for (var i = 1; i <= 30; i++)
          rec(i, mv: 2000 - i * 5, pumped: i == 10 ? 50 : 0),
      ]),
    );
    when(() => api.getConfig()).thenAnswer((_) async => configFixture());
    final repo = HistoryRepository(api, MemoryStorage());
    await tester.pumpWidget(
      MaterialApp(
        theme: buildTheme(Brightness.dark),
        localizationsDelegates: AppLocalizations.localizationsDelegates,
        supportedLocales: AppLocalizations.supportedLocales,
        home: Scaffold(
          body: HistoryPage(repository: repo, config: configFixture()),
        ),
      ),
    );
    await tester.pumpAndSettle();
    expect(find.byKey(const Key('history-chart')), findsOneWidget);
    expect(find.text('1 watering · 50 ml'), findsOneWidget);
    await tester.tap(find.text('7 d'));
    await tester.pumpAndSettle();
    expect(find.byKey(const Key('history-chart')), findsOneWidget);
  });

  testWidgets('empty history shows a hint', (tester) async {
    final api = MockApiClient();
    when(
      () => api.getHistory(
        since: any(named: 'since'),
        limit: any(named: 'limit'),
      ),
    ).thenAnswer((_) async => page(const []));
    final repo = HistoryRepository(api, MemoryStorage());
    await tester.pumpWidget(
      MaterialApp(
        theme: buildTheme(Brightness.dark),
        localizationsDelegates: AppLocalizations.localizationsDelegates,
        supportedLocales: AppLocalizations.supportedLocales,
        home: Scaffold(body: HistoryPage(repository: repo)),
      ),
    );
    await tester.pumpAndSettle();
    expect(
      find.text('No history yet. The pot records a value every 10 minutes.'),
      findsOneWidget,
    );
  });
}
