import 'dart:convert';
import 'dart:typed_data';

import 'prov_messages.dart';
import 'security1.dart';

/// Request/response channel to one provisioning endpoint ("prov-session", "prov-config",
/// "telegram"). BLE: write the characteristic, then read it.
abstract class ProvTransport {
  Future<Uint8List> exchange(String endpoint, Uint8List request);
}

class ProvisioningRequest {
  const ProvisioningRequest({
    required this.pop,
    required this.ssid,
    required this.password,
    this.telegramToken,
    this.telegramChatId,
  });

  final String pop;
  final String ssid;
  final String password;
  final String? telegramToken;
  final String? telegramChatId;

  bool get hasTelegram =>
      (telegramToken?.isNotEmpty ?? false) ||
      (telegramChatId?.isNotEmpty ?? false);
}

enum ProvisioningField { pop, ssid, password, telegramToken, telegramChatId }

final _tokenPattern = RegExp(r'^[0-9A-Za-z_:-]+$');
final _chatIdPattern = RegExp(r'^-?[0-9]+$');

/// Same rules as the firmware (lib/connectivity: parse_telegram_payload, Wi-Fi limits).
Set<ProvisioningField> validateProvisioning(ProvisioningRequest r) {
  final invalid = <ProvisioningField>{};
  if (r.pop.isEmpty) invalid.add(ProvisioningField.pop);
  final ssidBytes = utf8.encode(r.ssid).length;
  if (ssidBytes == 0 || ssidBytes > 32) invalid.add(ProvisioningField.ssid);
  if (utf8.encode(r.password).length > 64) {
    invalid.add(ProvisioningField.password);
  }
  if (r.hasTelegram) {
    final token = r.telegramToken ?? '';
    if (token.isEmpty ||
        token.length > 100 ||
        !_tokenPattern.hasMatch(token) ||
        !token.contains(':')) {
      invalid.add(ProvisioningField.telegramToken);
    }
    final chat = r.telegramChatId ?? '';
    if (chat.isEmpty || chat.length > 20 || !_chatIdPattern.hasMatch(chat)) {
      invalid.add(ProvisioningField.telegramChatId);
    }
  }
  return invalid;
}

enum ProvisioningError {
  wrongPop,
  wifiAuth,
  wifiNotFound,
  telegramRejected,
  timeout,
  transport,
}

class ProvisioningResult {
  const ProvisioningResult.success(this.ipAddress)
    : success = true,
      error = null,
      detail = null;
  const ProvisioningResult.failure(this.error, [this.detail])
    : success = false,
      ipAddress = null;

  final bool success;
  final String? ipAddress;
  final ProvisioningError? error;
  final String? detail;
}

enum ProvisioningStep {
  session,
  wifiConfig,
  telegram,
  apply,
  waitingForWifi,
  done,
}

/// Runs the provisioning sequence against a pot:
/// session (security 1) → Wi-Fi config → telegram (custom endpoint, before apply, because
/// the pot ends provisioning once Wi-Fi is up) → apply → poll status until connected/failed.
class Provisioner {
  Provisioner(
    this.transport, {
    this.statusInterval = const Duration(seconds: 1),
    this.maxStatusPolls = 30,
    this.onStep,
  });

  final ProvTransport transport;
  final Duration statusInterval;
  final int maxStatusPolls;
  final void Function(ProvisioningStep step)? onStep;

  Future<ProvisioningResult> run(ProvisioningRequest request) async {
    final session = Security1(request.pop);
    try {
      onStep?.call(ProvisioningStep.session);
      final cmd1 = await session.handleResponse0(
        await transport.exchange('prov-session', await session.command0()),
      );
      await session.handleResponse1(
        await transport.exchange('prov-session', cmd1),
      );
    } on ProvisioningException catch (e) {
      return ProvisioningResult.failure(ProvisioningError.wrongPop, e.message);
    } on Object catch (e) {
      return ProvisioningResult.failure(
        ProvisioningError.transport,
        e.toString(),
      );
    }

    try {
      Future<Uint8List> config(Uint8List payload) async => session.decrypt(
        await transport.exchange('prov-config', await session.encrypt(payload)),
      );

      onStep?.call(ProvisioningStep.wifiConfig);
      final setStatus = parseSetWifiConfigStatus(
        await config(encodeSetWifiConfig(request.ssid, request.password)),
      );
      if (setStatus != 0) {
        return ProvisioningResult.failure(
          ProvisioningError.transport,
          'wifi config rejected ($setStatus)',
        );
      }

      if (request.hasTelegram) {
        onStep?.call(ProvisioningStep.telegram);
        final payload = utf8.encode(
          '${request.telegramToken}\n${request.telegramChatId}',
        );
        final reply = utf8.decode(
          await session.decrypt(
            await transport.exchange(
              'telegram',
              await session.encrypt(payload),
            ),
          ),
        );
        if (reply != 'ok') {
          return const ProvisioningResult.failure(
            ProvisioningError.telegramRejected,
          );
        }
      }

      onStep?.call(ProvisioningStep.apply);
      final applyStatus = parseApplyWifiConfigStatus(
        await config(encodeApplyWifiConfig()),
      );
      if (applyStatus != 0) {
        return ProvisioningResult.failure(
          ProvisioningError.transport,
          'apply rejected ($applyStatus)',
        );
      }

      onStep?.call(ProvisioningStep.waitingForWifi);
      for (var i = 0; i < maxStatusPolls; i++) {
        if (i > 0) await Future<void>.delayed(statusInterval);
        final status = parseWifiStatus(await config(encodeGetWifiStatus()));
        if (status.state == WifiStatus.connected) {
          onStep?.call(ProvisioningStep.done);
          return ProvisioningResult.success(status.ip);
        }
        if (status.state == WifiStatus.failed) {
          return ProvisioningResult.failure(
            status.failReason == 0
                ? ProvisioningError.wifiAuth
                : ProvisioningError.wifiNotFound,
          );
        }
      }
      return const ProvisioningResult.failure(ProvisioningError.timeout);
    } on Object catch (e) {
      return ProvisioningResult.failure(
        ProvisioningError.transport,
        e.toString(),
      );
    }
  }
}
