// ignore_for_file: avoid_print
// Smoke test of the app's API client against a real pot (sim mode).
//   cd app && dart run tool/smoke_api.dart [host]      (default autopot.local)
// Reads status, config and sim, then toggles the light override and restores it.
import 'package:autopot/api/api_client.dart';
import 'package:autopot/api/models.dart';

Future<void> main(List<String> args) async {
  final host = args.isNotEmpty ? args.first : 'autopot.local';
  final api = ApiClient(ApiClient.baseUriFor(host));
  try {
    final s = await api.getStatus();
    print(
      'status: mode=${s.mode.name} status=${s.status.name} moisture=${s.moistureMv} mV '
      '(${s.moisturePct} %) light=${s.lightMv} mV gate=${s.lightGate.name} '
      'watering=${s.wateringState.name} tank_empty=${s.tankEmpty} fw=${s.firmwareVersion}',
    );
    final c = await api.getConfig();
    print('config: ${c.values.length} keys, portion_ml=${c['portion_ml']}');
    final schema = await api.getConfigSchema();
    print(
      'schema: ${schema.fields.length} fields, portion_ml ${schema['portion_ml']!.min}..${schema['portion_ml']!.max} ${schema['portion_ml']!.unit}',
    );
    if (s.mode == PotMode.sim) {
      final sim = await api.getSim();
      print(
        'sim: speed=${sim.speed} tank=${sim.tankMl} ml soil=${sim.soilMv} mV '
        'light=${sim.lightOverride} fault=${sim.fault}',
      );
      print(
        'put sim light dark -> accepted ${await api.putSim(const SimChange(lightOverride: 'dark'))}',
      );
      await Future<void>.delayed(const Duration(milliseconds: 400));
      print('sim now: light=${(await api.getSim()).lightOverride}');
      await api.putSim(SimChange(lightOverride: sim.lightOverride));
      print('restored light=${sim.lightOverride}');
    }
    var since = 0;
    var total = 0;
    var pages = 0;
    var newest = 0;
    while (true) {
      final page = await api.getHistory(since: since, limit: 100);
      total += page.records.length;
      pages++;
      newest = page.newest;
      if (!page.more || page.records.isEmpty) break;
      since = page.next;
    }
    print('history: $total records in $pages pages, newest seq $newest');
    final bad = await api.putConfig({'portion_ml': 9999});
    print(
      'invalid config put -> saved=${bad.saved} errors=${bad.errors.map((e) => '${e.key}:${e.reason}').join(',')}',
    );
    final pump = await api.pumpTest(waterMl: 10);
    print(
      'pump test 10 ml -> started=${pump.started} run_ms=${pump.runMs} error=${pump.error}',
    );
  } on ApiException catch (e) {
    print('error: $e');
  } finally {
    api.close();
  }
}
