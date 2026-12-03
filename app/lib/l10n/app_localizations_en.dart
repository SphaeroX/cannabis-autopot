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

  @override
  String get connectManualTitle => 'Enter the address';

  @override
  String get connectFoundTitle => 'Pots on this network';

  @override
  String statusConnected(String host) {
    return 'Connected · $host';
  }

  @override
  String statusOffline(String ago) {
    return 'Offline · last seen $ago';
  }

  @override
  String statusOfflineNever(String host) {
    return 'Offline · cannot reach $host';
  }

  @override
  String get chipNormal => 'Healthy';

  @override
  String get chipWatering => 'Watering';

  @override
  String get chipTankEmpty => 'Tank empty';

  @override
  String get chipFault => 'Fault';

  @override
  String get chipOffline => 'Offline';

  @override
  String get chipSim => 'Simulation';

  @override
  String get bannerTankEmptyTitle => 'Tank empty';

  @override
  String get bannerTankEmptyBody =>
      'Watering is blocked. Refill the tank, then press the refill button.';

  @override
  String get bannerMoistureFaultTitle => 'Moisture sensor fault';

  @override
  String get bannerMoistureFaultBody =>
      'Watering is blocked. Check the sensor and its cable.';

  @override
  String get bannerLightFaultTitle => 'Light sensor implausible';

  @override
  String get bannerLightFaultBody =>
      'Watering follows the failsafe window. Check the light sensor.';

  @override
  String get bannerOfflineTitle => 'Pot not reachable';

  @override
  String get bannerOfflineBody =>
      'Check that the pot has power and is on the same Wi-Fi.';

  @override
  String get moistureTitle => 'Soil moisture';

  @override
  String moistureRaw(String mv, String thr) {
    return '$mv mV raw · threshold $thr mV';
  }

  @override
  String get moistureUnknown => 'No measurement yet';

  @override
  String get nextRefill => 'Refill the tank, then press the refill button';

  @override
  String get nextSensor => 'Check the moisture sensor';

  @override
  String get nextPumping => 'Watering now';

  @override
  String get nextWaiting => 'Waiting for the water to reach the sensor';

  @override
  String nextPending(String ml) {
    return 'Dry · waters in the next dark phase ($ml ml)';
  }

  @override
  String get nextDry => 'Dry · waters at the next check';

  @override
  String get nextFine => 'Moist enough';

  @override
  String get tileLight => 'Light';

  @override
  String get tileTank => 'Tank';

  @override
  String get tileWatering => 'Watering';

  @override
  String get tileAirPump => 'Air pump';

  @override
  String get lightBright => 'Bright';

  @override
  String get lightDark => 'Dark';

  @override
  String get lightFailsafe => 'Failsafe';

  @override
  String get tankOk => 'OK';

  @override
  String get tankEmpty => 'Empty';

  @override
  String get wateringIdle => 'Idle';

  @override
  String get wateringPumping => 'Pumping';

  @override
  String get wateringWaiting => 'Settling';

  @override
  String get wateringCooldown => 'Resting';

  @override
  String get on => 'On';

  @override
  String get off => 'Off';

  @override
  String footer(String mode, String version, String uptime) {
    return '$mode · firmware $version · up $uptime';
  }

  @override
  String get modeSim => 'Simulation';

  @override
  String get modeReal => 'Real';

  @override
  String get simTitle => 'Simulation';

  @override
  String get simSpeed => 'Time-lapse';

  @override
  String get simTank => 'Tank';

  @override
  String get simEmptyTank => 'Empty tank';

  @override
  String get simFillTank => 'Fill tank';

  @override
  String get simLight => 'Grow light';

  @override
  String get simLightAuto => 'Auto';

  @override
  String get simLightBright => 'Bright';

  @override
  String get simLightDark => 'Dark';

  @override
  String get simFault => 'Fault';

  @override
  String get simFaultNone => 'None';

  @override
  String get simFaultMoisture => 'Moisture';

  @override
  String get simFaultLightSat => 'Light sat.';

  @override
  String get simFaultLightOpen => 'Light open';

  @override
  String get simButton => 'Press refill button';

  @override
  String get simDry => 'Dry the soil';

  @override
  String get actionFailed => 'The pot did not accept the change. Try again.';

  @override
  String get historyComingSoon => 'History';

  @override
  String get settingsTitle => 'Settings';

  @override
  String get cfg_opMode => 'Operating mode';

  @override
  String get cfg_moistDryMv => 'Dry point';

  @override
  String get cfg_moistWetMv => 'Wet point';

  @override
  String get cfg_moistThrMv => 'Watering threshold';

  @override
  String get cfg_moistHystMv => 'Hysteresis';

  @override
  String get cfg_moistSamples => 'Samples per reading';

  @override
  String get cfg_riseMinMv => 'Minimum rise after watering';

  @override
  String get cfg_refillDropMv => 'Rise that counts as refilled';

  @override
  String get cfg_sensMinMv => 'Sensor fault below';

  @override
  String get cfg_sensMaxMv => 'Sensor fault above';

  @override
  String get cfg_settleS => 'Wait before re-measuring';

  @override
  String get cfg_cycleS => 'Measuring interval';

  @override
  String get cfg_lightDarkPct => 'Dark below';

  @override
  String get cfg_lightConfirm => 'Readings to confirm dark';

  @override
  String get cfg_lightFailsafe => 'Failsafe';

  @override
  String get cfg_lightDarkMv => 'Always dark below';

  @override
  String get cfg_lightSatMv => 'Saturated at';

  @override
  String get cfg_fsWinStart => 'Failsafe window start';

  @override
  String get cfg_fsWinEnd => 'Failsafe window end';

  @override
  String get cfg_pumpMaxRunS => 'Maximum pump run';

  @override
  String get cfg_pumpFlowMlmin => 'Pump flow';

  @override
  String get cfg_portionMl => 'Portion';

  @override
  String get cfg_pumpRampMs => 'Soft start';

  @override
  String get cfg_airOnMin => 'Air pump on';

  @override
  String get cfg_airOffMin => 'Air pump off';

  @override
  String get settingsAppearance => 'Appearance';

  @override
  String get themeSystem => 'System';

  @override
  String get themeLight => 'Light';

  @override
  String get themeDark => 'Dark';

  @override
  String get settingsWatering => 'Watering';

  @override
  String get settingsLightGate => 'Light gate';

  @override
  String get settingsAirPump => 'Air pump';

  @override
  String get settingsSensor => 'Sensor';

  @override
  String get settingsDevice => 'Device';

  @override
  String get settingsCalibrate => 'Calibrate the moisture sensor';

  @override
  String get settingsRestart => 'Restart the pot';

  @override
  String get settingsForget => 'Forget this pot';

  @override
  String get settingsRestartHint => 'Restart the pot to apply the changes.';

  @override
  String get settingsRestarting => 'The pot is restarting…';

  @override
  String get settingsLoadFailed =>
      'The settings could not be loaded. Check the connection and try again.';

  @override
  String editAllowed(String min, String max, String unit) {
    return 'Allowed: $min – $max $unit';
  }

  @override
  String get editInvalidNumber => 'Enter a whole number';

  @override
  String editServerError(String reason) {
    return 'The pot rejected this value ($reason).';
  }

  @override
  String get valueModeSim => 'Simulation';

  @override
  String get valueModeReal => 'Real hardware';

  @override
  String get valueFailsafeWindow => 'Time window';

  @override
  String get valueFailsafeBlock => 'Block';

  @override
  String get calTitle => 'Calibrate the moisture sensor';

  @override
  String get calIntro =>
      'Take two readings: one with the sensor dry in air, one in the watered substrate after it drained for 30 minutes.';

  @override
  String get calDryStep => '1. Sensor dry, in the air';

  @override
  String get calWetStep => '2. Sensor in watered substrate';

  @override
  String get calTakeDry => 'Take dry reading';

  @override
  String get calTakeWet => 'Take wet reading';

  @override
  String calSaved(String mv) {
    return 'Saved: $mv mV';
  }

  @override
  String calErrDryNotAboveWet(String mv) {
    return 'Rejected ($mv mV): the dry point must be higher than the wet point.';
  }

  @override
  String calErrSpan(String mv) {
    return 'Rejected ($mv mV): dry and wet are too close together (at least 300 mV).';
  }

  @override
  String calErrRange(String mv) {
    return 'Rejected ($mv mV): the reading is outside the allowed range.';
  }

  @override
  String calErrSensor(String mv) {
    return 'The sensor reports a fault ($mv mV). Check the cable and try again.';
  }

  @override
  String get calRestart => 'Restart the pot to apply';

  @override
  String get historyTitle => 'History';

  @override
  String get historyEmpty =>
      'No history yet. The pot records a value every 10 minutes.';

  @override
  String get range24h => '24 h';

  @override
  String get range7d => '7 d';

  @override
  String get range30d => '30 d';

  @override
  String historyWaterings(int count, String ml) {
    String _temp0 = intl.Intl.pluralLogic(
      count,
      locale: localeName,
      other: '$count waterings',
      one: '1 watering',
    );
    return '$_temp0 · $ml ml';
  }

  @override
  String get historyMoisture => 'Soil moisture';

  @override
  String get historyLight => 'Grow light';

  @override
  String get historyMoistureAxisPct => '%';

  @override
  String get historyMoistureAxisMv => 'mV';

  @override
  String historyUpdated(String ago) {
    return 'Updated $ago ago';
  }

  @override
  String get historyOffline =>
      'Showing saved history; the pot is not reachable.';

  @override
  String get trendTitle => 'Last 24 hours';

  @override
  String get waterTitle => 'Manual watering';

  @override
  String get waterHint =>
      'Runs the pump once now. The pot\'s safety limits still apply.';

  @override
  String get waterNow => 'Water now';

  @override
  String get waterDialogTitle => 'Water now?';

  @override
  String get waterAmount => 'Amount (ml)';

  @override
  String get waterAmountInvalid => 'Enter 1 to 500 ml.';

  @override
  String get waterCancel => 'Cancel';

  @override
  String get waterConfirm => 'Water';

  @override
  String waterStarted(int ml, int seconds) {
    return 'Pumping $ml ml ($seconds s).';
  }

  @override
  String waterClamped(int seconds) {
    return 'Pumping for $seconds s, the hard maximum. Less water than requested.';
  }

  @override
  String get waterBusy => 'The pot is already watering. Try again in a moment.';

  @override
  String get waterOverrideTitle => 'Safety lock active';

  @override
  String get waterBlockedTank =>
      'The pot reports an empty tank. Pumping dry can damage the pump.';

  @override
  String get waterBlockedSensor =>
      'The moisture sensor reports a fault, so the pot cannot check the soil.';

  @override
  String get waterOverrideQuestion =>
      'Pump anyway? Only do this if you have checked the pot.';

  @override
  String get waterOverride => 'Pump anyway';

  @override
  String get settingsFirmware => 'Firmware update';

  @override
  String get otaTitle => 'Firmware update';

  @override
  String otaCurrent(String version) {
    return 'Running on the pot: $version';
  }

  @override
  String get otaCurrentUnknown => 'Running on the pot: unknown (not reachable)';

  @override
  String get otaHint =>
      'Choose firmware.bin from a build (pio run -e esp32dev). The pot installs it into its second slot, restarts and checks itself; if the check fails it returns to the current version.';

  @override
  String get otaPick => 'Choose file';

  @override
  String otaFile(String name, int size, String version) {
    return '$name · $size KB · version $version';
  }

  @override
  String get otaNewer => 'Newer than the running version.';

  @override
  String get otaSameOrOlder =>
      'Same or older than the running version. Installing needs a confirmation.';

  @override
  String get otaUnknownVersion =>
      'The versions cannot be compared. Installing needs a confirmation.';

  @override
  String get otaInstall => 'Install';

  @override
  String get otaInstallAnyway => 'Install anyway';

  @override
  String get otaConfirmTitle => 'Install this version?';

  @override
  String otaConfirmBody(String current, String next) {
    return 'The pot runs $current. The file contains $next. Install it anyway?';
  }

  @override
  String get otaCancel => 'Cancel';

  @override
  String otaUploading(int percent) {
    return 'Uploading… $percent %';
  }

  @override
  String get otaRestarting => 'Installed. The pot restarts, please wait…';

  @override
  String otaDone(String version) {
    return 'Done: the pot runs $version. It checks itself for up to 2 minutes and returns to the old version if something fails.';
  }

  @override
  String otaRolledBack(String version) {
    return 'The pot went back to $version: the new firmware failed its self-test.';
  }

  @override
  String get otaErrInvalid => 'This file is not a firmware for this pot.';

  @override
  String get otaErrEmpty => 'The file is empty.';

  @override
  String get otaErrTooLarge =>
      'The file is larger than the pot\'s firmware slot (3 MB).';

  @override
  String get otaErrNeedsConfirm =>
      'The pot refused an older or unknown version without confirmation.';

  @override
  String get otaErrOffline => 'The pot is not reachable.';

  @override
  String get otaErrTimeout =>
      'The pot did not come back within 2 minutes. Check it and the Wi-Fi.';

  @override
  String get otaErrServer =>
      'The update failed on the pot. The current firmware keeps running.';
}
