import 'dart:math' as math;

import 'package:flutter/material.dart';

import 'theme.dart';

/// "1 482": thousands separated by a space (design copy rule).
String fmtInt(int value) {
  final digits = value.abs().toString();
  final buf = StringBuffer(value < 0 ? '-' : '');
  for (var i = 0; i < digits.length; i++) {
    if (i > 0 && (digits.length - i) % 3 == 0) buf.write(' ');
    buf.write(digits[i]);
  }
  return buf.toString();
}

/// "3 h 12 min", "4 min", "2 d 5 h".
String fmtDuration(Duration d) {
  if (d.inDays > 0) return '${d.inDays} d ${d.inHours % 24} h';
  if (d.inHours > 0) return '${d.inHours} h ${d.inMinutes % 60} min';
  if (d.inMinutes > 0) return '${d.inMinutes} min';
  return '${d.inSeconds} s';
}

enum Tone { leaf, water, danger, warning, sim, muted }

Color toneColor(AutopotColors c, Tone t) => switch (t) {
  Tone.leaf => c.leaf,
  Tone.water => c.water,
  Tone.danger => c.danger,
  Tone.warning => c.warning,
  Tone.sim => c.sim,
  Tone.muted => c.inkMuted,
};

Color toneSoft(AutopotColors c, Tone t) => switch (t) {
  Tone.leaf => c.leafSoft,
  Tone.water => c.waterSoft,
  Tone.danger => c.dangerSoft,
  Tone.warning => c.surfaceHigh,
  Tone.sim => c.simSoft,
  Tone.muted => c.surfaceHigh,
};

class StatusChip extends StatelessWidget {
  const StatusChip({super.key, required this.label, required this.tone});
  final String label;
  final Tone tone;

  @override
  Widget build(BuildContext context) {
    final c = AutopotColors.of(context);
    return Container(
      padding: const EdgeInsets.symmetric(horizontal: 12, vertical: 6),
      decoration: BoxDecoration(
        color: toneSoft(c, tone),
        borderRadius: BorderRadius.circular(999),
      ),
      child: Row(
        mainAxisSize: MainAxisSize.min,
        children: [
          Container(
            width: 8,
            height: 8,
            decoration: BoxDecoration(
              color: toneColor(c, tone),
              shape: BoxShape.circle,
            ),
          ),
          const SizedBox(width: 6),
          Text(
            label,
            style: Theme.of(context).textTheme.bodySmall?.copyWith(
              color: toneColor(c, tone),
              fontWeight: FontWeight.w700,
            ),
          ),
        ],
      ),
    );
  }
}

class AlertBanner extends StatelessWidget {
  const AlertBanner({
    super.key,
    required this.title,
    required this.body,
    required this.tone,
    this.icon,
  });
  final String title;
  final String body;
  final Tone tone;
  final IconData? icon;

  @override
  Widget build(BuildContext context) {
    final c = AutopotColors.of(context);
    final color = toneColor(c, tone);
    return Container(
      padding: const EdgeInsets.all(16),
      decoration: BoxDecoration(
        color: toneSoft(c, tone),
        borderRadius: BorderRadius.circular(16),
        border: Border.all(color: color.withValues(alpha: 0.4)),
      ),
      child: Row(
        crossAxisAlignment: CrossAxisAlignment.start,
        children: [
          Icon(icon ?? Icons.error_outline, color: color),
          const SizedBox(width: 12),
          Expanded(
            child: Column(
              crossAxisAlignment: CrossAxisAlignment.start,
              children: [
                Text(
                  title,
                  style: Theme.of(context).textTheme.titleMedium
                      ?.copyWith(color: color),
                ),
                const SizedBox(height: 4),
                Text(body, style: Theme.of(context).textTheme.bodyMedium),
              ],
            ),
          ),
        ],
      ),
    );
  }
}

class MetricTile extends StatelessWidget {
  const MetricTile({
    super.key,
    required this.label,
    required this.value,
    required this.icon,
    this.caption,
    this.tone = Tone.muted,
  });

  final String label;
  final String value;
  final String? caption;
  final IconData icon;
  final Tone tone;

  @override
  Widget build(BuildContext context) {
    final c = AutopotColors.of(context);
    final t = Theme.of(context).textTheme;
    return Card(
      child: Padding(
        padding: const EdgeInsets.all(16),
        child: Column(
          crossAxisAlignment: CrossAxisAlignment.start,
          children: [
            Row(
              children: [
                Icon(icon, size: 20, color: toneColor(c, tone)),
                const SizedBox(width: 8),
                Text(label.toUpperCase(), style: t.labelSmall),
              ],
            ),
            const SizedBox(height: 12),
            Text(value, style: t.titleLarge),
            if (caption != null) ...[
              const SizedBox(height: 2),
              Text(caption!, style: t.bodySmall),
            ],
          ],
        ),
      ),
    );
  }
}

/// Ring with the moisture percentage and a tick at the watering threshold.
class MoistureRing extends StatelessWidget {
  const MoistureRing({
    super.key,
    required this.fraction,
    this.threshold,
    this.size = 120,
  });
  final double fraction; // 0..1
  final double? threshold; // 0..1
  final double size;

  @override
  Widget build(BuildContext context) {
    final c = AutopotColors.of(context);
    return CustomPaint(
      size: Size.square(size),
      painter: _RingPainter(
        fraction.clamp(0, 1),
        threshold,
        c.surfaceHigh,
        c.water,
        c.ink,
      ),
    );
  }
}

class _RingPainter extends CustomPainter {
  _RingPainter(this.fraction, this.threshold, this.track, this.fill, this.tick);
  final double fraction;
  final double? threshold;
  final Color track, fill, tick;

  @override
  void paint(Canvas canvas, Size size) {
    const stroke = 12.0;
    final rect = Offset.zero & size;
    final arcRect = rect.deflate(stroke / 2);
    const start = -math.pi / 2;
    final base = Paint()
      ..style = PaintingStyle.stroke
      ..strokeWidth = stroke
      ..strokeCap = StrokeCap.round;
    canvas.drawArc(arcRect, 0, 2 * math.pi, false, base..color = track);
    if (fraction > 0) {
      canvas.drawArc(
        arcRect,
        start,
        2 * math.pi * fraction,
        false,
        base..color = fill,
      );
    }
    if (threshold != null) {
      final angle = start + 2 * math.pi * threshold!.clamp(0, 1);
      final r = arcRect.width / 2;
      final center = rect.center;
      final inner =
          center +
          Offset(math.cos(angle), math.sin(angle)) * (r - stroke / 2 - 2);
      final outer =
          center +
          Offset(math.cos(angle), math.sin(angle)) * (r + stroke / 2 + 2);
      canvas.drawLine(
        inner,
        outer,
        Paint()
          ..color = tick
          ..strokeWidth = 2,
      );
    }
  }

  @override
  bool shouldRepaint(_RingPainter old) =>
      old.fraction != fraction ||
      old.threshold != threshold ||
      old.fill != fill;
}

/// Small helper: a titled card section.
class SectionCard extends StatelessWidget {
  const SectionCard({
    super.key,
    required this.title,
    required this.child,
    this.tone,
  });
  final String title;
  final Widget child;
  final Tone? tone;

  @override
  Widget build(BuildContext context) {
    final c = AutopotColors.of(context);
    return Card(
      shape: RoundedRectangleBorder(
        borderRadius: BorderRadius.circular(24),
        side: BorderSide(
          color: tone == null
              ? c.border
              : toneColor(c, tone!).withValues(alpha: 0.5),
        ),
      ),
      child: Padding(
        padding: const EdgeInsets.all(20),
        child: Column(
          crossAxisAlignment: CrossAxisAlignment.start,
          children: [
            Text(
              title.toUpperCase(),
              style: Theme.of(context).textTheme.labelSmall
                  ?.copyWith(color: tone == null ? null : toneColor(c, tone!)),
            ),
            const SizedBox(height: 12),
            child,
          ],
        ),
      ),
    );
  }
}
