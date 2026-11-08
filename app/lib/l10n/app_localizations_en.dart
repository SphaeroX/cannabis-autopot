// ignore: unused_import
import 'package:intl/intl.dart' as intl;

import 'app_localizations.dart';

// ignore_for_file: type=lint

/// The translations for English (`en`).
class AppLocalizationsEn extends AppLocalizations {
  AppLocalizationsEn([String locale = 'en']) : super(locale);

  @override
  String get appTitle => 'Autopot';

  @override
  String get navStatus => 'Status';

  @override
  String get navHistory => 'History';

  @override
  String get navSettings => 'Settings';

  @override
  String get connectTitle => 'Connect to your pot';

  @override
  String get connectSearching => 'Searching the local network…';

  @override
  String connectFound(String name) {
    return 'Found $name';
  }

  @override
  String get connectNotFound =>
      'No pot found on this network. Enter its address or set up a new pot.';

  @override
  String get connectManualLabel => 'Address';

  @override
  String get connectManualHint => 'autopot.local or 192.168.x.x';

  @override
  String get connectButton => 'Connect';

  @override
  String get connectSetupNew => 'Set up a new pot';

  @override
  String get connectRetry => 'Search again';

  @override
  String get setupTitle => 'Set up a new pot';

  @override
  String get setupScanning => 'Looking for pots nearby…';

  @override
  String get setupNoDevices =>
      'No pot in Bluetooth range. Power the pot and keep the phone close.';

  @override
  String get setupBluetoothOff =>
      'Bluetooth is off. Turn it on to set up the pot.';

  @override
  String get setupPermissionDenied =>
      'Bluetooth permission is missing. Allow it in the system settings.';

  @override
  String get setupPopLabel => 'Pairing code';

  @override
  String get setupPopHelp => 'Shown in the pot\'s boot log, e.g. pot-1a2b3c4d';

  @override
  String get setupSsidLabel => 'Wi-Fi name';

  @override
  String get setupPasswordLabel => 'Wi-Fi password';

  @override
  String get setupWifiHelp => '2.4 GHz network';

  @override
  String get setupTelegramTitle => 'Telegram alarms (optional)';

  @override
  String get setupTokenLabel => 'Bot token';

  @override
  String get setupChatLabel => 'Chat ID';

  @override
  String get setupStart => 'Set up pot';

  @override
  String get setupFieldInvalid => 'Check this value';

  @override
  String get setupStepSession => 'Pairing securely…';

  @override
  String get setupStepWifi => 'Sending Wi-Fi details…';

  @override
  String get setupStepTelegram => 'Sending Telegram details…';

  @override
  String get setupStepApply => 'Joining the Wi-Fi…';

  @override
  String get setupStepWaiting => 'Waiting for the pot to connect…';

  @override
  String setupDone(String ip) {
    return 'The pot is online at $ip';
  }

  @override
  String get setupOpenDashboard => 'Open status';

  @override
  String get setupErrorWrongPop =>
      'The pairing code is wrong. Check it in the pot\'s boot log and try again.';

  @override
  String get setupErrorWifiAuth =>
      'The Wi-Fi password is wrong. Restart the pot and try again.';

  @override
  String get setupErrorWifiNotFound =>
      'The pot cannot find this Wi-Fi. Use a 2.4 GHz network in range.';

  @override
  String get setupErrorTelegram =>
      'The Telegram details were rejected. Check token and chat ID.';

  @override
  String get setupErrorTimeout =>
      'The pot did not report back in time. Check its log and try again.';

  @override
  String get setupErrorTransport =>
      'The Bluetooth connection failed. Move closer and try again.';

  @override
  String get setupTryAgain => 'Try again';

  @override
  String get commonCancel => 'Cancel';

  @override
  String get commonSave => 'Save';

  @override
  String get commonRetry => 'Retry';
}
