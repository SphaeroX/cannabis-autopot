import 'dart:convert';
import 'dart:io';

import 'package:autopot/api/api_client.dart';
import 'package:autopot/api/models.dart';
import 'package:mocktail/mocktail.dart';

class MockApiClient extends Mock implements ApiClient {}

Map<String, dynamic> fixtureJson(String name) =>
    jsonDecode(File('../tests/api/$name').readAsStringSync())
        as Map<String, dynamic>;

PotStatus statusFixture([void Function(Map<String, dynamic> j)? edit]) {
  final j = fixtureJson('status.json');
  edit?.call(j);
  return PotStatus.fromJson(j);
}

PotConfig configFixture() => PotConfig.fromJson(fixtureJson('config.json'));

SimState simFixture([void Function(Map<String, dynamic> j)? edit]) {
  final j = fixtureJson('sim.json');
  edit?.call(j);
  return SimState.fromJson(j);
}

void registerApiFallbacks() {
  registerFallbackValue(const SimChange());
  registerFallbackValue(<String, int>{});
}
