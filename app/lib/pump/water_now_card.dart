import 'package:flutter/material.dart';

import '../api/api_client.dart';
import '../api/models.dart';
import '../l10n/app_localizations.dart';
import '../ui/theme.dart';
import '../ui/widgets.dart';

/// "Water now" on the status screen (Task 21): asks for the amount, starts a manual run
/// and, when the pot's safety lock blocks it, asks a second time before overriding.
class WaterNowCard extends StatefulWidget {
  const WaterNowCard({
    super.key,
    required this.api,
    this.defaultMl,
    this.onStarted,
  });

  final ApiClient api;

  /// The configured portion (`portion_ml`); 50 ml when unknown.
  final int? defaultMl;

  /// Called after a run started (e.g. to refresh the status).
  final VoidCallback? onStarted;

  static const minMl = 1;
  static const maxMl = 500;

  @override
  State<WaterNowCard> createState() => _WaterNowCardState();
}

class _WaterNowCardState extends State<WaterNowCard> {
  bool _busy = false;
  String? _message;
  bool _ok = false;

  Future<void> _start() async {
    final ml = await _askAmount();
    if (ml == null || !mounted) return;
    setState(() => _busy = true);
    try {
      var result = await widget.api.pumpTest(waterMl: ml);
      if (!mounted) return;
      if (result.error == 'blocked') {
        setState(() => _busy = false);
        final confirmed = await _askOverride(result.reason);
        if (confirmed != true || !mounted) {
          if (mounted) setState(() => _message = null);
          return;
        }
        setState(() => _busy = true);
        result = await widget.api.pumpTest(waterMl: ml, override: true);
      }
      _show(result, ml);
    } on ApiException {
      if (mounted) {
        _setMessage(AppLocalizations.of(context).actionFailed, ok: false);
      }
    } finally {
      if (mounted) setState(() => _busy = false);
    }
  }

  void _show(PumpTestResult result, int ml) {
    if (!mounted) return;
    final l = AppLocalizations.of(context);
    final seconds = (result.runMs / 1000).round();
    if (result.started) {
      _setMessage(
        result.clamped ? l.waterClamped(seconds) : l.waterStarted(ml, seconds),
        ok: true,
      );
      widget.onStarted?.call();
    } else if (result.error == 'busy') {
      _setMessage(l.waterBusy, ok: false);
    } else {
      _setMessage(l.actionFailed, ok: false);
    }
  }

  void _setMessage(String text, {required bool ok}) {
    if (!mounted) return;
    setState(() {
      _message = text;
      _ok = ok;
    });
  }

  Future<int?> _askAmount() => showDialog<int>(
    context: context,
    builder: (_) => _AmountDialog(initialMl: widget.defaultMl ?? 50),
  );

  Future<bool?> _askOverride(String? reason) => showDialog<bool>(
    context: context,
    builder: (context) {
      final l = AppLocalizations.of(context);
      final c = AutopotColors.of(context);
      return AlertDialog(
        icon: Icon(Icons.warning_amber_rounded, color: c.danger),
        title: Text(l.waterOverrideTitle),
        content: Text(
          '${reason == 'moisture_fault' ? l.waterBlockedSensor : l.waterBlockedTank}'
          '\n\n${l.waterOverrideQuestion}',
        ),
        actions: [
          TextButton(
            key: const Key('water-cancel'),
            onPressed: () => Navigator.of(context).pop(false),
            child: Text(l.waterCancel),
          ),
          FilledButton(
            key: const Key('water-override'),
            style: FilledButton.styleFrom(
              backgroundColor: c.danger,
              foregroundColor: Colors.black,
            ),
            onPressed: () => Navigator.of(context).pop(true),
            child: Text(l.waterOverride),
          ),
        ],
      );
    },
  );

  @override
  Widget build(BuildContext context) {
    final l = AppLocalizations.of(context);
    final c = AutopotColors.of(context);
    return SectionCard(
      title: l.waterTitle,
      child: Column(
        crossAxisAlignment: CrossAxisAlignment.stretch,
        children: [
          Text(l.waterHint, style: Theme.of(context).textTheme.bodySmall),
          const SizedBox(height: 12),
          FilledButton.icon(
            key: const Key('water-now'),
            onPressed: _busy ? null : _start,
            icon: _busy
                ? const SizedBox.square(
                    dimension: 18,
                    child: CircularProgressIndicator(strokeWidth: 2),
                  )
                : const Icon(Icons.water_drop_outlined),
            label: Text(l.waterNow),
          ),
          if (_message != null) ...[
            const SizedBox(height: 12),
            Text(
              _message!,
              key: const Key('water-message'),
              style: TextStyle(color: _ok ? c.leaf : c.danger),
            ),
          ],
        ],
      ),
    );
  }
}

/// Asks for the amount; owns its text controller so it outlives the closing animation.
class _AmountDialog extends StatefulWidget {
  const _AmountDialog({required this.initialMl});
  final int initialMl;

  @override
  State<_AmountDialog> createState() => _AmountDialogState();
}

class _AmountDialogState extends State<_AmountDialog> {
  late final TextEditingController _controller = TextEditingController(
    text: '${widget.initialMl}',
  );
  String? _error;

  @override
  void dispose() {
    _controller.dispose();
    super.dispose();
  }

  void _submit() {
    final ml = int.tryParse(_controller.text.trim());
    if (ml == null || ml < WaterNowCard.minMl || ml > WaterNowCard.maxMl) {
      setState(() => _error = AppLocalizations.of(context).waterAmountInvalid);
      return;
    }
    Navigator.of(context).pop(ml);
  }

  @override
  Widget build(BuildContext context) {
    final l = AppLocalizations.of(context);
    return AlertDialog(
      title: Text(l.waterDialogTitle),
      content: TextField(
        controller: _controller,
        autofocus: true,
        keyboardType: TextInputType.number,
        decoration: InputDecoration(
          labelText: l.waterAmount,
          suffixText: 'ml',
          errorText: _error,
        ),
        onSubmitted: (_) => _submit(),
      ),
      actions: [
        TextButton(
          key: const Key('water-cancel'),
          onPressed: () => Navigator.of(context).pop(),
          child: Text(l.waterCancel),
        ),
        FilledButton(
          key: const Key('water-confirm'),
          onPressed: _submit,
          child: Text(l.waterConfirm),
        ),
      ],
    );
  }
}
