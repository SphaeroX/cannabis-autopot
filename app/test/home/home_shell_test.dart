import 'package:autopot/home/home_shell.dart';
import 'package:autopot/pump/water_now_card.dart';
import 'package:autopot/status/status_controller.dart';
import 'package:flutter_test/flutter_test.dart';

import '../support/api_fakes.dart';

void main() {
  test('the status tab offers "Water now" with the configured portion', () {
    final api = MockApiClient();
    final status = StatusController(api)..config = configFixture();
    final extras = HomeShell.defaultStatusExtras(api, status);
    final card = extras.whereType<WaterNowCard>().single;
    expect(card.defaultMl, 50);
    expect(card.api, same(api));
  });
}
