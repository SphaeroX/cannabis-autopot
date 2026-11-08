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
