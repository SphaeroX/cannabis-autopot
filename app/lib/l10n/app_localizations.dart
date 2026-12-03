import 'dart:async';

import 'package:flutter/foundation.dart';
import 'package:flutter/widgets.dart';
import 'package:flutter_localizations/flutter_localizations.dart';
import 'package:intl/intl.dart' as intl;

import 'app_localizations_en.dart';

// ignore_for_file: type=lint

/// Callers can lookup localized strings with an instance of AppLocalizations
/// returned by `AppLocalizations.of(context)`.
///
/// Applications need to include `AppLocalizations.delegate()` in their app's
/// `localizationDelegates` list, and the locales they support in the app's
/// `supportedLocales` list. For example:
///
/// ```dart
/// import 'l10n/app_localizations.dart';
///
/// return MaterialApp(
///   localizationsDelegates: AppLocalizations.localizationsDelegates,
///   supportedLocales: AppLocalizations.supportedLocales,
///   home: MyApplicationHome(),
/// );
/// ```
///
/// ## Update pubspec.yaml
///
/// Please make sure to update your pubspec.yaml to include the following
/// packages:
///
/// ```yaml
/// dependencies:
///   # Internationalization support.
///   flutter_localizations:
///     sdk: flutter
///   intl: any # Use the pinned version from flutter_localizations
///
///   # Rest of dependencies
/// ```
///
/// ## iOS Applications
///
/// iOS applications define key application metadata, including supported
/// locales, in an Info.plist file that is built into the application bundle.
/// To configure the locales supported by your app, you’ll need to edit this
/// file.
///
/// First, open your project’s ios/Runner.xcworkspace Xcode workspace file.
/// Then, in the Project Navigator, open the Info.plist file under the Runner
/// project’s Runner folder.
///
/// Next, select the Information Property List item, select Add Item from the
/// Editor menu, then select Localizations from the pop-up menu.
///
/// Select and expand the newly-created Localizations item then, for each
/// locale your application supports, add a new item and select the locale
/// you wish to add from the pop-up menu in the Value field. This list should
/// be consistent with the languages listed in the AppLocalizations.supportedLocales
/// property.
abstract class AppLocalizations {
  AppLocalizations(String locale)
    : localeName = intl.Intl.canonicalizedLocale(locale.toString());

  final String localeName;

  static AppLocalizations of(BuildContext context) {
    return Localizations.of<AppLocalizations>(context, AppLocalizations)!;
  }

  static const LocalizationsDelegate<AppLocalizations> delegate =
      _AppLocalizationsDelegate();

  /// A list of this localizations delegate along with the default localizations
  /// delegates.
  ///
  /// Returns a list of localizations delegates containing this delegate along with
  /// GlobalMaterialLocalizations.delegate, GlobalCupertinoLocalizations.delegate,
  /// and GlobalWidgetsLocalizations.delegate.
  ///
  /// Additional delegates can be added by appending to this list in
  /// MaterialApp. This list does not have to be used at all if a custom list
  /// of delegates is preferred or required.
  static const List<LocalizationsDelegate<dynamic>> localizationsDelegates =
      <LocalizationsDelegate<dynamic>>[
        delegate,
        GlobalMaterialLocalizations.delegate,
        GlobalCupertinoLocalizations.delegate,
        GlobalWidgetsLocalizations.delegate,
      ];

  /// A list of this localizations delegate's supported locales.
  static const List<Locale> supportedLocales = <Locale>[Locale('en')];

  /// No description provided for @appTitle.
  ///
  /// In en, this message translates to:
  /// **'Autopot'**
  String get appTitle;

  /// No description provided for @navStatus.
  ///
  /// In en, this message translates to:
  /// **'Status'**
  String get navStatus;

  /// No description provided for @navHistory.
  ///
  /// In en, this message translates to:
  /// **'History'**
  String get navHistory;

  /// No description provided for @navSettings.
  ///
  /// In en, this message translates to:
  /// **'Settings'**
  String get navSettings;

  /// No description provided for @connectTitle.
  ///
  /// In en, this message translates to:
  /// **'Connect to your pot'**
  String get connectTitle;

  /// No description provided for @connectSearching.
  ///
  /// In en, this message translates to:
  /// **'Searching the local network…'**
  String get connectSearching;

  /// No description provided for @connectFound.
  ///
  /// In en, this message translates to:
  /// **'Found {name}'**
  String connectFound(String name);

  /// No description provided for @connectNotFound.
  ///
  /// In en, this message translates to:
  /// **'No pot found on this network. Enter its address or set up a new pot.'**
  String get connectNotFound;

  /// No description provided for @connectManualLabel.
  ///
  /// In en, this message translates to:
  /// **'Address'**
  String get connectManualLabel;

  /// No description provided for @connectManualHint.
  ///
  /// In en, this message translates to:
  /// **'autopot.local or 192.168.x.x'**
  String get connectManualHint;

  /// No description provided for @connectButton.
  ///
  /// In en, this message translates to:
  /// **'Connect'**
  String get connectButton;

  /// No description provided for @connectSetupNew.
  ///
  /// In en, this message translates to:
  /// **'Set up a new pot'**
  String get connectSetupNew;

  /// No description provided for @connectRetry.
  ///
  /// In en, this message translates to:
  /// **'Search again'**
  String get connectRetry;

  /// No description provided for @setupTitle.
  ///
  /// In en, this message translates to:
  /// **'Set up a new pot'**
  String get setupTitle;

  /// No description provided for @setupScanning.
  ///
  /// In en, this message translates to:
  /// **'Looking for pots nearby…'**
  String get setupScanning;

  /// No description provided for @setupNoDevices.
  ///
  /// In en, this message translates to:
  /// **'No pot in Bluetooth range. Power the pot and keep the phone close.'**
  String get setupNoDevices;

  /// No description provided for @setupBluetoothOff.
  ///
  /// In en, this message translates to:
  /// **'Bluetooth is off. Turn it on to set up the pot.'**
  String get setupBluetoothOff;

  /// No description provided for @setupPermissionDenied.
  ///
  /// In en, this message translates to:
  /// **'Bluetooth permission is missing. Allow it in the system settings.'**
  String get setupPermissionDenied;

  /// No description provided for @setupPopLabel.
  ///
  /// In en, this message translates to:
  /// **'Pairing code'**
  String get setupPopLabel;

  /// No description provided for @setupPopHelp.
  ///
  /// In en, this message translates to:
  /// **'Shown in the pot\'s boot log, e.g. pot-1a2b3c4d'**
  String get setupPopHelp;

  /// No description provided for @setupSsidLabel.
  ///
  /// In en, this message translates to:
  /// **'Wi-Fi name'**
  String get setupSsidLabel;

  /// No description provided for @setupPasswordLabel.
  ///
  /// In en, this message translates to:
  /// **'Wi-Fi password'**
  String get setupPasswordLabel;

  /// No description provided for @setupWifiHelp.
  ///
  /// In en, this message translates to:
  /// **'2.4 GHz network'**
  String get setupWifiHelp;

  /// No description provided for @setupTelegramTitle.
  ///
  /// In en, this message translates to:
  /// **'Telegram alarms (optional)'**
  String get setupTelegramTitle;

  /// No description provided for @setupTokenLabel.
  ///
  /// In en, this message translates to:
  /// **'Bot token'**
  String get setupTokenLabel;

  /// No description provided for @setupChatLabel.
  ///
  /// In en, this message translates to:
  /// **'Chat ID'**
  String get setupChatLabel;

  /// No description provided for @setupStart.
  ///
  /// In en, this message translates to:
  /// **'Set up pot'**
  String get setupStart;

  /// No description provided for @setupFieldInvalid.
  ///
  /// In en, this message translates to:
  /// **'Check this value'**
  String get setupFieldInvalid;

  /// No description provided for @setupStepSession.
  ///
  /// In en, this message translates to:
  /// **'Pairing securely…'**
  String get setupStepSession;

  /// No description provided for @setupStepWifi.
  ///
  /// In en, this message translates to:
  /// **'Sending Wi-Fi details…'**
  String get setupStepWifi;

  /// No description provided for @setupStepTelegram.
  ///
  /// In en, this message translates to:
  /// **'Sending Telegram details…'**
  String get setupStepTelegram;

  /// No description provided for @setupStepApply.
  ///
  /// In en, this message translates to:
  /// **'Joining the Wi-Fi…'**
  String get setupStepApply;

  /// No description provided for @setupStepWaiting.
  ///
  /// In en, this message translates to:
  /// **'Waiting for the pot to connect…'**
  String get setupStepWaiting;

  /// No description provided for @setupDone.
  ///
  /// In en, this message translates to:
  /// **'The pot is online at {ip}'**
  String setupDone(String ip);

  /// No description provided for @setupOpenDashboard.
  ///
  /// In en, this message translates to:
  /// **'Open status'**
  String get setupOpenDashboard;

  /// No description provided for @setupErrorWrongPop.
  ///
  /// In en, this message translates to:
  /// **'The pairing code is wrong. Check it in the pot\'s boot log and try again.'**
  String get setupErrorWrongPop;

  /// No description provided for @setupErrorWifiAuth.
  ///
  /// In en, this message translates to:
  /// **'The Wi-Fi password is wrong. Restart the pot and try again.'**
  String get setupErrorWifiAuth;

  /// No description provided for @setupErrorWifiNotFound.
  ///
  /// In en, this message translates to:
  /// **'The pot cannot find this Wi-Fi. Use a 2.4 GHz network in range.'**
  String get setupErrorWifiNotFound;

  /// No description provided for @setupErrorTelegram.
  ///
  /// In en, this message translates to:
  /// **'The Telegram details were rejected. Check token and chat ID.'**
  String get setupErrorTelegram;

  /// No description provided for @setupErrorTimeout.
  ///
  /// In en, this message translates to:
  /// **'The pot did not report back in time. Check its log and try again.'**
  String get setupErrorTimeout;

  /// No description provided for @setupErrorTransport.
  ///
  /// In en, this message translates to:
  /// **'The Bluetooth connection failed. Move closer and try again.'**
  String get setupErrorTransport;

  /// No description provided for @setupTryAgain.
  ///
  /// In en, this message translates to:
  /// **'Try again'**
  String get setupTryAgain;

  /// No description provided for @commonCancel.
  ///
  /// In en, this message translates to:
  /// **'Cancel'**
  String get commonCancel;

  /// No description provided for @commonSave.
  ///
  /// In en, this message translates to:
  /// **'Save'**
  String get commonSave;

  /// No description provided for @commonRetry.
  ///
  /// In en, this message translates to:
  /// **'Retry'**
  String get commonRetry;

  /// No description provided for @connectManualTitle.
  ///
  /// In en, this message translates to:
  /// **'Enter the address'**
  String get connectManualTitle;

  /// No description provided for @connectFoundTitle.
  ///
  /// In en, this message translates to:
  /// **'Pots on this network'**
  String get connectFoundTitle;

  /// No description provided for @statusConnected.
  ///
  /// In en, this message translates to:
  /// **'Connected · {host}'**
  String statusConnected(String host);

  /// No description provided for @statusOffline.
  ///
  /// In en, this message translates to:
  /// **'Offline · last seen {ago}'**
  String statusOffline(String ago);

  /// No description provided for @statusOfflineNever.
  ///
  /// In en, this message translates to:
  /// **'Offline · cannot reach {host}'**
  String statusOfflineNever(String host);

  /// No description provided for @chipNormal.
  ///
  /// In en, this message translates to:
  /// **'Healthy'**
  String get chipNormal;

  /// No description provided for @chipWatering.
  ///
  /// In en, this message translates to:
  /// **'Watering'**
  String get chipWatering;

  /// No description provided for @chipTankEmpty.
  ///
  /// In en, this message translates to:
  /// **'Tank empty'**
  String get chipTankEmpty;

  /// No description provided for @chipFault.
  ///
  /// In en, this message translates to:
  /// **'Fault'**
  String get chipFault;

  /// No description provided for @chipOffline.
  ///
  /// In en, this message translates to:
  /// **'Offline'**
  String get chipOffline;

  /// No description provided for @chipSim.
  ///
  /// In en, this message translates to:
  /// **'Simulation'**
  String get chipSim;

  /// No description provided for @bannerTankEmptyTitle.
  ///
  /// In en, this message translates to:
  /// **'Tank empty'**
  String get bannerTankEmptyTitle;

  /// No description provided for @bannerTankEmptyBody.
  ///
  /// In en, this message translates to:
  /// **'Watering is blocked. Refill the tank, then press the refill button.'**
  String get bannerTankEmptyBody;

  /// No description provided for @bannerMoistureFaultTitle.
  ///
  /// In en, this message translates to:
  /// **'Moisture sensor fault'**
  String get bannerMoistureFaultTitle;

  /// No description provided for @bannerMoistureFaultBody.
  ///
  /// In en, this message translates to:
  /// **'Watering is blocked. Check the sensor and its cable.'**
  String get bannerMoistureFaultBody;

  /// No description provided for @bannerLightFaultTitle.
  ///
  /// In en, this message translates to:
  /// **'Light sensor implausible'**
  String get bannerLightFaultTitle;

  /// No description provided for @bannerLightFaultBody.
  ///
  /// In en, this message translates to:
  /// **'Watering follows the failsafe window. Check the light sensor.'**
  String get bannerLightFaultBody;

  /// No description provided for @bannerOfflineTitle.
  ///
  /// In en, this message translates to:
  /// **'Pot not reachable'**
  String get bannerOfflineTitle;

  /// No description provided for @bannerOfflineBody.
  ///
  /// In en, this message translates to:
  /// **'Check that the pot has power and is on the same Wi-Fi.'**
  String get bannerOfflineBody;

  /// No description provided for @moistureTitle.
  ///
  /// In en, this message translates to:
  /// **'Soil moisture'**
  String get moistureTitle;

  /// No description provided for @moistureRaw.
  ///
  /// In en, this message translates to:
  /// **'{mv} mV raw · threshold {thr} mV'**
  String moistureRaw(String mv, String thr);

  /// No description provided for @moistureUnknown.
  ///
  /// In en, this message translates to:
  /// **'No measurement yet'**
  String get moistureUnknown;

  /// No description provided for @nextRefill.
  ///
  /// In en, this message translates to:
  /// **'Refill the tank, then press the refill button'**
  String get nextRefill;

  /// No description provided for @nextSensor.
  ///
  /// In en, this message translates to:
  /// **'Check the moisture sensor'**
  String get nextSensor;

  /// No description provided for @nextPumping.
  ///
  /// In en, this message translates to:
  /// **'Watering now'**
  String get nextPumping;

  /// No description provided for @nextWaiting.
  ///
  /// In en, this message translates to:
  /// **'Waiting for the water to reach the sensor'**
  String get nextWaiting;

  /// No description provided for @nextPending.
  ///
  /// In en, this message translates to:
  /// **'Dry · waters in the next dark phase ({ml} ml)'**
  String nextPending(String ml);

  /// No description provided for @nextDry.
  ///
  /// In en, this message translates to:
  /// **'Dry · waters at the next check'**
  String get nextDry;

  /// No description provided for @nextFine.
  ///
  /// In en, this message translates to:
  /// **'Moist enough'**
  String get nextFine;

  /// No description provided for @tileLight.
  ///
  /// In en, this message translates to:
  /// **'Light'**
  String get tileLight;

  /// No description provided for @tileTank.
  ///
  /// In en, this message translates to:
  /// **'Tank'**
  String get tileTank;

  /// No description provided for @tileWatering.
  ///
  /// In en, this message translates to:
  /// **'Watering'**
  String get tileWatering;

  /// No description provided for @tileAirPump.
  ///
  /// In en, this message translates to:
  /// **'Air pump'**
  String get tileAirPump;

  /// No description provided for @lightBright.
  ///
  /// In en, this message translates to:
  /// **'Bright'**
  String get lightBright;

  /// No description provided for @lightDark.
  ///
  /// In en, this message translates to:
  /// **'Dark'**
  String get lightDark;

  /// No description provided for @lightFailsafe.
  ///
  /// In en, this message translates to:
  /// **'Failsafe'**
  String get lightFailsafe;

  /// No description provided for @tankOk.
  ///
  /// In en, this message translates to:
  /// **'OK'**
  String get tankOk;

  /// No description provided for @tankEmpty.
  ///
  /// In en, this message translates to:
  /// **'Empty'**
  String get tankEmpty;

  /// No description provided for @wateringIdle.
  ///
  /// In en, this message translates to:
  /// **'Idle'**
  String get wateringIdle;

  /// No description provided for @wateringPumping.
  ///
  /// In en, this message translates to:
  /// **'Pumping'**
  String get wateringPumping;

  /// No description provided for @wateringWaiting.
  ///
  /// In en, this message translates to:
  /// **'Settling'**
  String get wateringWaiting;

  /// No description provided for @wateringCooldown.
  ///
  /// In en, this message translates to:
  /// **'Resting'**
  String get wateringCooldown;

  /// No description provided for @on.
  ///
  /// In en, this message translates to:
  /// **'On'**
  String get on;

  /// No description provided for @off.
  ///
  /// In en, this message translates to:
  /// **'Off'**
  String get off;

  /// No description provided for @footer.
  ///
  /// In en, this message translates to:
  /// **'{mode} · firmware {version} · up {uptime}'**
  String footer(String mode, String version, String uptime);

  /// No description provided for @modeSim.
  ///
  /// In en, this message translates to:
  /// **'Simulation'**
  String get modeSim;

  /// No description provided for @modeReal.
  ///
  /// In en, this message translates to:
  /// **'Real'**
  String get modeReal;

  /// No description provided for @simTitle.
  ///
  /// In en, this message translates to:
  /// **'Simulation'**
  String get simTitle;

  /// No description provided for @simSpeed.
  ///
  /// In en, this message translates to:
  /// **'Time-lapse'**
  String get simSpeed;

  /// No description provided for @simTank.
  ///
  /// In en, this message translates to:
  /// **'Tank'**
  String get simTank;

  /// No description provided for @simEmptyTank.
  ///
  /// In en, this message translates to:
  /// **'Empty tank'**
  String get simEmptyTank;

  /// No description provided for @simFillTank.
  ///
  /// In en, this message translates to:
  /// **'Fill tank'**
  String get simFillTank;

  /// No description provided for @simLight.
  ///
  /// In en, this message translates to:
  /// **'Grow light'**
  String get simLight;

  /// No description provided for @simLightAuto.
  ///
  /// In en, this message translates to:
  /// **'Auto'**
  String get simLightAuto;

  /// No description provided for @simLightBright.
  ///
  /// In en, this message translates to:
  /// **'Bright'**
  String get simLightBright;

  /// No description provided for @simLightDark.
  ///
  /// In en, this message translates to:
  /// **'Dark'**
  String get simLightDark;

  /// No description provided for @simFault.
  ///
  /// In en, this message translates to:
  /// **'Fault'**
  String get simFault;

  /// No description provided for @simFaultNone.
  ///
  /// In en, this message translates to:
  /// **'None'**
  String get simFaultNone;

  /// No description provided for @simFaultMoisture.
  ///
  /// In en, this message translates to:
  /// **'Moisture'**
  String get simFaultMoisture;

  /// No description provided for @simFaultLightSat.
  ///
  /// In en, this message translates to:
  /// **'Light sat.'**
  String get simFaultLightSat;

  /// No description provided for @simFaultLightOpen.
  ///
  /// In en, this message translates to:
  /// **'Light open'**
  String get simFaultLightOpen;

  /// No description provided for @simButton.
  ///
  /// In en, this message translates to:
  /// **'Press refill button'**
  String get simButton;

  /// No description provided for @simDry.
  ///
  /// In en, this message translates to:
  /// **'Dry the soil'**
  String get simDry;

  /// No description provided for @actionFailed.
  ///
  /// In en, this message translates to:
  /// **'The pot did not accept the change. Try again.'**
  String get actionFailed;

  /// No description provided for @historyComingSoon.
  ///
  /// In en, this message translates to:
  /// **'History'**
  String get historyComingSoon;

  /// No description provided for @settingsTitle.
  ///
  /// In en, this message translates to:
  /// **'Settings'**
  String get settingsTitle;

  /// No description provided for @cfg_opMode.
  ///
  /// In en, this message translates to:
  /// **'Operating mode'**
  String get cfg_opMode;

  /// No description provided for @cfg_moistDryMv.
  ///
  /// In en, this message translates to:
  /// **'Dry point'**
  String get cfg_moistDryMv;

  /// No description provided for @cfg_moistWetMv.
  ///
  /// In en, this message translates to:
  /// **'Wet point'**
  String get cfg_moistWetMv;

  /// No description provided for @cfg_moistThrMv.
  ///
  /// In en, this message translates to:
  /// **'Watering threshold'**
  String get cfg_moistThrMv;

  /// No description provided for @cfg_moistHystMv.
  ///
  /// In en, this message translates to:
  /// **'Hysteresis'**
  String get cfg_moistHystMv;

  /// No description provided for @cfg_moistSamples.
  ///
  /// In en, this message translates to:
  /// **'Samples per reading'**
  String get cfg_moistSamples;

  /// No description provided for @cfg_riseMinMv.
  ///
  /// In en, this message translates to:
  /// **'Minimum rise after watering'**
  String get cfg_riseMinMv;

  /// No description provided for @cfg_refillDropMv.
  ///
  /// In en, this message translates to:
  /// **'Rise that counts as refilled'**
  String get cfg_refillDropMv;

  /// No description provided for @cfg_sensMinMv.
  ///
  /// In en, this message translates to:
  /// **'Sensor fault below'**
  String get cfg_sensMinMv;

  /// No description provided for @cfg_sensMaxMv.
  ///
  /// In en, this message translates to:
  /// **'Sensor fault above'**
  String get cfg_sensMaxMv;

  /// No description provided for @cfg_settleS.
  ///
  /// In en, this message translates to:
  /// **'Wait before re-measuring'**
  String get cfg_settleS;

  /// No description provided for @cfg_cycleS.
  ///
  /// In en, this message translates to:
  /// **'Measuring interval'**
  String get cfg_cycleS;

  /// No description provided for @cfg_lightDarkPct.
  ///
  /// In en, this message translates to:
  /// **'Dark below'**
  String get cfg_lightDarkPct;

  /// No description provided for @cfg_lightConfirm.
  ///
  /// In en, this message translates to:
  /// **'Readings to confirm dark'**
  String get cfg_lightConfirm;

  /// No description provided for @cfg_lightFailsafe.
  ///
  /// In en, this message translates to:
  /// **'Failsafe'**
  String get cfg_lightFailsafe;

  /// No description provided for @cfg_lightDarkMv.
  ///
  /// In en, this message translates to:
  /// **'Always dark below'**
  String get cfg_lightDarkMv;

  /// No description provided for @cfg_lightSatMv.
  ///
  /// In en, this message translates to:
  /// **'Saturated at'**
  String get cfg_lightSatMv;

  /// No description provided for @cfg_fsWinStart.
  ///
  /// In en, this message translates to:
  /// **'Failsafe window start'**
  String get cfg_fsWinStart;

  /// No description provided for @cfg_fsWinEnd.
  ///
  /// In en, this message translates to:
  /// **'Failsafe window end'**
  String get cfg_fsWinEnd;

  /// No description provided for @cfg_pumpMaxRunS.
  ///
  /// In en, this message translates to:
  /// **'Maximum pump run'**
  String get cfg_pumpMaxRunS;

  /// No description provided for @cfg_pumpFlowMlmin.
  ///
  /// In en, this message translates to:
  /// **'Pump flow'**
  String get cfg_pumpFlowMlmin;

  /// No description provided for @cfg_portionMl.
  ///
  /// In en, this message translates to:
  /// **'Portion'**
  String get cfg_portionMl;

  /// No description provided for @cfg_pumpRampMs.
  ///
  /// In en, this message translates to:
  /// **'Soft start'**
  String get cfg_pumpRampMs;

  /// No description provided for @cfg_airOnMin.
  ///
  /// In en, this message translates to:
  /// **'Air pump on'**
  String get cfg_airOnMin;

  /// No description provided for @cfg_airOffMin.
  ///
  /// In en, this message translates to:
  /// **'Air pump off'**
  String get cfg_airOffMin;

  /// No description provided for @settingsAppearance.
  ///
  /// In en, this message translates to:
  /// **'Appearance'**
  String get settingsAppearance;

  /// No description provided for @themeSystem.
  ///
  /// In en, this message translates to:
  /// **'System'**
  String get themeSystem;

  /// No description provided for @themeLight.
  ///
  /// In en, this message translates to:
  /// **'Light'**
  String get themeLight;

  /// No description provided for @themeDark.
  ///
  /// In en, this message translates to:
  /// **'Dark'**
  String get themeDark;

  /// No description provided for @settingsWatering.
  ///
  /// In en, this message translates to:
  /// **'Watering'**
  String get settingsWatering;

  /// No description provided for @settingsLightGate.
  ///
  /// In en, this message translates to:
  /// **'Light gate'**
  String get settingsLightGate;

  /// No description provided for @settingsAirPump.
  ///
  /// In en, this message translates to:
  /// **'Air pump'**
  String get settingsAirPump;

  /// No description provided for @settingsSensor.
  ///
  /// In en, this message translates to:
  /// **'Sensor'**
  String get settingsSensor;

  /// No description provided for @settingsDevice.
  ///
  /// In en, this message translates to:
  /// **'Device'**
  String get settingsDevice;

  /// No description provided for @settingsCalibrate.
  ///
  /// In en, this message translates to:
  /// **'Calibrate the moisture sensor'**
  String get settingsCalibrate;

  /// No description provided for @settingsRestart.
  ///
  /// In en, this message translates to:
  /// **'Restart the pot'**
  String get settingsRestart;

  /// No description provided for @settingsForget.
  ///
  /// In en, this message translates to:
  /// **'Forget this pot'**
  String get settingsForget;

  /// No description provided for @settingsRestartHint.
  ///
  /// In en, this message translates to:
  /// **'Restart the pot to apply the changes.'**
  String get settingsRestartHint;

  /// No description provided for @settingsRestarting.
  ///
  /// In en, this message translates to:
  /// **'The pot is restarting…'**
  String get settingsRestarting;

  /// No description provided for @settingsLoadFailed.
  ///
  /// In en, this message translates to:
  /// **'The settings could not be loaded. Check the connection and try again.'**
  String get settingsLoadFailed;

  /// No description provided for @editAllowed.
  ///
  /// In en, this message translates to:
  /// **'Allowed: {min} – {max} {unit}'**
  String editAllowed(String min, String max, String unit);

  /// No description provided for @editInvalidNumber.
  ///
  /// In en, this message translates to:
  /// **'Enter a whole number'**
  String get editInvalidNumber;

  /// No description provided for @editServerError.
  ///
  /// In en, this message translates to:
  /// **'The pot rejected this value ({reason}).'**
  String editServerError(String reason);

  /// No description provided for @valueModeSim.
  ///
  /// In en, this message translates to:
  /// **'Simulation'**
  String get valueModeSim;

  /// No description provided for @valueModeReal.
  ///
  /// In en, this message translates to:
  /// **'Real hardware'**
  String get valueModeReal;

  /// No description provided for @valueFailsafeWindow.
  ///
  /// In en, this message translates to:
  /// **'Time window'**
  String get valueFailsafeWindow;

  /// No description provided for @valueFailsafeBlock.
  ///
  /// In en, this message translates to:
  /// **'Block'**
  String get valueFailsafeBlock;

  /// No description provided for @calTitle.
  ///
  /// In en, this message translates to:
  /// **'Calibrate the moisture sensor'**
  String get calTitle;

  /// No description provided for @calIntro.
  ///
  /// In en, this message translates to:
  /// **'Take two readings: one with the sensor dry in air, one in the watered substrate after it drained for 30 minutes.'**
  String get calIntro;

  /// No description provided for @calDryStep.
  ///
  /// In en, this message translates to:
  /// **'1. Sensor dry, in the air'**
  String get calDryStep;

  /// No description provided for @calWetStep.
  ///
  /// In en, this message translates to:
  /// **'2. Sensor in watered substrate'**
  String get calWetStep;

  /// No description provided for @calTakeDry.
  ///
  /// In en, this message translates to:
  /// **'Take dry reading'**
  String get calTakeDry;

  /// No description provided for @calTakeWet.
  ///
  /// In en, this message translates to:
  /// **'Take wet reading'**
  String get calTakeWet;

  /// No description provided for @calSaved.
  ///
  /// In en, this message translates to:
  /// **'Saved: {mv} mV'**
  String calSaved(String mv);

  /// No description provided for @calErrDryNotAboveWet.
  ///
  /// In en, this message translates to:
  /// **'Rejected ({mv} mV): the dry point must be higher than the wet point.'**
  String calErrDryNotAboveWet(String mv);

  /// No description provided for @calErrSpan.
  ///
  /// In en, this message translates to:
  /// **'Rejected ({mv} mV): dry and wet are too close together (at least 300 mV).'**
  String calErrSpan(String mv);

  /// No description provided for @calErrRange.
  ///
  /// In en, this message translates to:
  /// **'Rejected ({mv} mV): the reading is outside the allowed range.'**
  String calErrRange(String mv);

  /// No description provided for @calErrSensor.
  ///
  /// In en, this message translates to:
  /// **'The sensor reports a fault ({mv} mV). Check the cable and try again.'**
  String calErrSensor(String mv);

  /// No description provided for @calRestart.
  ///
  /// In en, this message translates to:
  /// **'Restart the pot to apply'**
  String get calRestart;

  /// No description provided for @historyTitle.
  ///
  /// In en, this message translates to:
  /// **'History'**
  String get historyTitle;

  /// No description provided for @historyEmpty.
  ///
  /// In en, this message translates to:
  /// **'No history yet. The pot records a value every 10 minutes.'**
  String get historyEmpty;

  /// No description provided for @range24h.
  ///
  /// In en, this message translates to:
  /// **'24 h'**
  String get range24h;

  /// No description provided for @range7d.
  ///
  /// In en, this message translates to:
  /// **'7 d'**
  String get range7d;

  /// No description provided for @range30d.
  ///
  /// In en, this message translates to:
  /// **'30 d'**
  String get range30d;

  /// No description provided for @historyWaterings.
  ///
  /// In en, this message translates to:
  /// **'{count, plural, =1{1 watering} other{{count} waterings}} · {ml} ml'**
  String historyWaterings(int count, String ml);

  /// No description provided for @historyMoisture.
  ///
  /// In en, this message translates to:
  /// **'Soil moisture'**
  String get historyMoisture;

  /// No description provided for @historyLight.
  ///
  /// In en, this message translates to:
  /// **'Grow light'**
  String get historyLight;

  /// No description provided for @historyMoistureAxisPct.
  ///
  /// In en, this message translates to:
  /// **'%'**
  String get historyMoistureAxisPct;

  /// No description provided for @historyMoistureAxisMv.
  ///
  /// In en, this message translates to:
  /// **'mV'**
  String get historyMoistureAxisMv;

  /// No description provided for @historyUpdated.
  ///
  /// In en, this message translates to:
  /// **'Updated {ago} ago'**
  String historyUpdated(String ago);

  /// No description provided for @historyOffline.
  ///
  /// In en, this message translates to:
  /// **'Showing saved history; the pot is not reachable.'**
  String get historyOffline;

  /// No description provided for @trendTitle.
  ///
  /// In en, this message translates to:
  /// **'Last 24 hours'**
  String get trendTitle;

  /// No description provided for @waterTitle.
  ///
  /// In en, this message translates to:
  /// **'Manual watering'**
  String get waterTitle;

  /// No description provided for @waterHint.
  ///
  /// In en, this message translates to:
  /// **'Runs the pump once now. The pot\'s safety limits still apply.'**
  String get waterHint;

  /// No description provided for @waterNow.
  ///
  /// In en, this message translates to:
  /// **'Water now'**
  String get waterNow;

  /// No description provided for @waterDialogTitle.
  ///
  /// In en, this message translates to:
  /// **'Water now?'**
  String get waterDialogTitle;

  /// No description provided for @waterAmount.
  ///
  /// In en, this message translates to:
  /// **'Amount (ml)'**
  String get waterAmount;

  /// No description provided for @waterAmountInvalid.
  ///
  /// In en, this message translates to:
  /// **'Enter 1 to 500 ml.'**
  String get waterAmountInvalid;

  /// No description provided for @waterCancel.
  ///
  /// In en, this message translates to:
  /// **'Cancel'**
  String get waterCancel;

  /// No description provided for @waterConfirm.
  ///
  /// In en, this message translates to:
  /// **'Water'**
  String get waterConfirm;

  /// No description provided for @waterStarted.
  ///
  /// In en, this message translates to:
  /// **'Pumping {ml} ml ({seconds} s).'**
  String waterStarted(int ml, int seconds);

  /// No description provided for @waterClamped.
  ///
  /// In en, this message translates to:
  /// **'Pumping for {seconds} s, the hard maximum. Less water than requested.'**
  String waterClamped(int seconds);

  /// No description provided for @waterBusy.
  ///
  /// In en, this message translates to:
  /// **'The pot is already watering. Try again in a moment.'**
  String get waterBusy;

  /// No description provided for @waterOverrideTitle.
  ///
  /// In en, this message translates to:
  /// **'Safety lock active'**
  String get waterOverrideTitle;

  /// No description provided for @waterBlockedTank.
  ///
  /// In en, this message translates to:
  /// **'The pot reports an empty tank. Pumping dry can damage the pump.'**
  String get waterBlockedTank;

  /// No description provided for @waterBlockedSensor.
  ///
  /// In en, this message translates to:
  /// **'The moisture sensor reports a fault, so the pot cannot check the soil.'**
  String get waterBlockedSensor;

  /// No description provided for @waterOverrideQuestion.
  ///
  /// In en, this message translates to:
  /// **'Pump anyway? Only do this if you have checked the pot.'**
  String get waterOverrideQuestion;

  /// No description provided for @waterOverride.
  ///
  /// In en, this message translates to:
  /// **'Pump anyway'**
  String get waterOverride;

  /// No description provided for @settingsFirmware.
  ///
  /// In en, this message translates to:
  /// **'Firmware update'**
  String get settingsFirmware;

  /// No description provided for @otaTitle.
  ///
  /// In en, this message translates to:
  /// **'Firmware update'**
  String get otaTitle;

  /// No description provided for @otaCurrent.
  ///
  /// In en, this message translates to:
  /// **'Running on the pot: {version}'**
  String otaCurrent(String version);

  /// No description provided for @otaCurrentUnknown.
  ///
  /// In en, this message translates to:
  /// **'Running on the pot: unknown (not reachable)'**
  String get otaCurrentUnknown;

  /// No description provided for @otaHint.
  ///
  /// In en, this message translates to:
  /// **'Choose firmware.bin from a build (pio run -e esp32dev). The pot installs it into its second slot, restarts and checks itself; if the check fails it returns to the current version.'**
  String get otaHint;

  /// No description provided for @otaPick.
  ///
  /// In en, this message translates to:
  /// **'Choose file'**
  String get otaPick;

  /// No description provided for @otaFile.
  ///
  /// In en, this message translates to:
  /// **'{name} · {size} KB · version {version}'**
  String otaFile(String name, int size, String version);

  /// No description provided for @otaNewer.
  ///
  /// In en, this message translates to:
  /// **'Newer than the running version.'**
  String get otaNewer;

  /// No description provided for @otaSameOrOlder.
  ///
  /// In en, this message translates to:
  /// **'Same or older than the running version. Installing needs a confirmation.'**
  String get otaSameOrOlder;

  /// No description provided for @otaUnknownVersion.
  ///
  /// In en, this message translates to:
  /// **'The versions cannot be compared. Installing needs a confirmation.'**
  String get otaUnknownVersion;

  /// No description provided for @otaInstall.
  ///
  /// In en, this message translates to:
  /// **'Install'**
  String get otaInstall;

  /// No description provided for @otaInstallAnyway.
  ///
  /// In en, this message translates to:
  /// **'Install anyway'**
  String get otaInstallAnyway;

  /// No description provided for @otaConfirmTitle.
  ///
  /// In en, this message translates to:
  /// **'Install this version?'**
  String get otaConfirmTitle;

  /// No description provided for @otaConfirmBody.
  ///
  /// In en, this message translates to:
  /// **'The pot runs {current}. The file contains {next}. Install it anyway?'**
  String otaConfirmBody(String current, String next);

  /// No description provided for @otaCancel.
  ///
  /// In en, this message translates to:
  /// **'Cancel'**
  String get otaCancel;

  /// No description provided for @otaUploading.
  ///
  /// In en, this message translates to:
  /// **'Uploading… {percent} %'**
  String otaUploading(int percent);

  /// No description provided for @otaRestarting.
  ///
  /// In en, this message translates to:
  /// **'Installed. The pot restarts, please wait…'**
  String get otaRestarting;

  /// No description provided for @otaDone.
  ///
  /// In en, this message translates to:
  /// **'Done: the pot runs {version}. It checks itself for up to 2 minutes and returns to the old version if something fails.'**
  String otaDone(String version);

  /// No description provided for @otaRolledBack.
  ///
  /// In en, this message translates to:
  /// **'The pot went back to {version}: the new firmware failed its self-test.'**
  String otaRolledBack(String version);

  /// No description provided for @otaErrInvalid.
  ///
  /// In en, this message translates to:
  /// **'This file is not a firmware for this pot.'**
  String get otaErrInvalid;

  /// No description provided for @otaErrEmpty.
  ///
  /// In en, this message translates to:
  /// **'The file is empty.'**
  String get otaErrEmpty;

  /// No description provided for @otaErrTooLarge.
  ///
  /// In en, this message translates to:
  /// **'The file is larger than the pot\'s firmware slot (3 MB).'**
  String get otaErrTooLarge;

  /// No description provided for @otaErrNeedsConfirm.
  ///
  /// In en, this message translates to:
  /// **'The pot refused an older or unknown version without confirmation.'**
  String get otaErrNeedsConfirm;

  /// No description provided for @otaErrOffline.
  ///
  /// In en, this message translates to:
  /// **'The pot is not reachable.'**
  String get otaErrOffline;

  /// No description provided for @otaErrTimeout.
  ///
  /// In en, this message translates to:
  /// **'The pot did not come back within 2 minutes. Check it and the Wi-Fi.'**
  String get otaErrTimeout;

  /// No description provided for @otaErrServer.
  ///
  /// In en, this message translates to:
  /// **'The update failed on the pot. The current firmware keeps running.'**
  String get otaErrServer;
}

class _AppLocalizationsDelegate
    extends LocalizationsDelegate<AppLocalizations> {
  const _AppLocalizationsDelegate();

  @override
  Future<AppLocalizations> load(Locale locale) {
    return SynchronousFuture<AppLocalizations>(lookupAppLocalizations(locale));
  }

  @override
  bool isSupported(Locale locale) =>
      <String>['en'].contains(locale.languageCode);

  @override
  bool shouldReload(_AppLocalizationsDelegate old) => false;
}

AppLocalizations lookupAppLocalizations(Locale locale) {
  // Lookup logic when only language code is specified.
  switch (locale.languageCode) {
    case 'en':
      return AppLocalizationsEn();
  }

  throw FlutterError(
    'AppLocalizations.delegate failed to load unsupported locale "$locale". This is likely '
    'an issue with the localizations generation tool. Please file an issue '
    'on GitHub with a reproducible sample app and the gen-l10n configuration '
    'that was used.',
  );
}
