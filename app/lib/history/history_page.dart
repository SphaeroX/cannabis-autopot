import 'package:fl_chart/fl_chart.dart';
import 'package:flutter/material.dart';

import '../api/models.dart';
import '../l10n/app_localizations.dart';
import '../ui/theme.dart';
import '../ui/widgets.dart';
import 'history_repository.dart';

/// History tab: moisture over time with watering events, dark phases as a band.
class HistoryPage extends StatefulWidget {
  const HistoryPage({super.key, required this.repository, this.config});

  final HistoryRepository repository;
  final PotConfig? config;

  @override
  State<HistoryPage> createState() => _HistoryPageState();
}

class _HistoryPageState extends State<HistoryPage> {
  Duration _range = const Duration(hours: 24);

  HistoryRepository get repo => widget.repository;

  @override
  void initState() {
    super.initState();
    repo.addListener(_changed);
    repo.sync();
  }

  void _changed() => setState(() {});

  @override
  void dispose() {
    repo.removeListener(_changed);
    super.dispose();
  }

  @override
  Widget build(BuildContext context) {
    final l = AppLocalizations.of(context);
    final t = Theme.of(context).textTheme;
    final window = chartWindow(repo.records, _range);
    final waterings = window.where((r) => r.pumpedMl > 0).toList();
    final ml = waterings.fold<int>(0, (sum, r) => sum + r.pumpedMl);
    return RefreshIndicator(
      onRefresh: repo.sync,
      child: ListView(
        padding: const EdgeInsets.all(16),
        children: [
          Text(l.historyTitle, style: t.titleLarge),
          const SizedBox(height: 16),
          SegmentedButton<Duration>(
            showSelectedIcon: false,
            segments: [
              ButtonSegment(
                value: const Duration(hours: 24),
                label: Text(l.range24h),
              ),
              ButtonSegment(
                value: const Duration(days: 7),
                label: Text(l.range7d),
              ),
              ButtonSegment(
                value: const Duration(days: 30),
                label: Text(l.range30d),
              ),
            ],
            selected: {_range},
            onSelectionChanged: (v) => setState(() => _range = v.first),
          ),
          if (repo.lastError != null) ...[
            const SizedBox(height: 16),
            AlertBanner(
              title: l.historyOffline,
              body: '',
              tone: Tone.warning,
              icon: Icons.wifi_off,
            ),
          ],
          const SizedBox(height: 16),
          if (window.isEmpty)
            Padding(
              padding: const EdgeInsets.symmetric(vertical: 32),
              child: Text(
                l.historyEmpty,
                textAlign: TextAlign.center,
                style: t.bodyMedium,
              ),
            )
          else ...[
            SectionCard(
              title: l.historyMoisture,
              child: SizedBox(
                height: 220,
                child: MoistureChart(
                  key: const Key('history-chart'),
                  records: window,
                  config: widget.config,
                ),
              ),
            ),
            const SizedBox(height: 12),
            Text(
              l.historyWaterings(waterings.length, fmtInt(ml)),
              style: t.bodyMedium,
            ),
          ],
        ],
      ),
    );
  }
}

/// Moisture line (percent with a calibration, else mV), watering dots, dark-phase band.
class MoistureChart extends StatelessWidget {
  const MoistureChart({
    super.key,
    required this.records,
    this.config,
    this.compact = false,
  });

  final List<HistoryRecord> records;
  final PotConfig? config;
  final bool compact;

  @override
  Widget build(BuildContext context) {
    final c = AutopotColors.of(context);
    final dry = config?['moist_dry_mv'];
    final wet = config?['moist_wet_mv'];
    final usePct = dry != null && wet != null && dry > wet;
    double? y(HistoryRecord r) {
      if (r.moistureMv < 0) return null;
      if (!usePct) return r.moistureMv.toDouble();
      return moisturePercent(r.moistureMv, dry: dry, wet: wet)?.toDouble();
    }

    final start = records.first.ts.toDouble();
    double x(HistoryRecord r) => (r.ts - start) / 3600.0; // hours
    final spots = <FlSpot>[
      for (final r in records)
        if (y(r) != null) FlSpot(x(r), y(r)!),
    ];
    final waterSpots = <FlSpot>[
      for (final r in records)
        if (r.pumpedMl > 0 && y(r) != null) FlSpot(x(r), y(r)!),
    ];
    final dark = <VerticalRangeAnnotation>[];
    for (var i = 0; i < records.length; i++) {
      if (!records[i].dark) continue;
      final from = x(records[i]);
      final to = i + 1 < records.length ? x(records[i + 1]) : from + 1 / 6;
      dark.add(VerticalRangeAnnotation(x1: from, x2: to, color: c.surfaceHigh));
    }
    final maxX = records.length > 1 ? x(records.last) : 1.0;
    return LineChart(
      LineChartData(
        clipData: const FlClipData.all(),
        minX: 0,
        maxX: maxX <= 0 ? 1 : maxX,
        minY: usePct ? 0 : null,
        maxY: usePct ? 100 : null,
        rangeAnnotations: RangeAnnotations(verticalRangeAnnotations: dark),
        gridData: FlGridData(
          show: !compact,
          drawVerticalLine: false,
          getDrawingHorizontalLine: (_) =>
              FlLine(color: c.border, strokeWidth: 1),
        ),
        borderData: FlBorderData(show: false),
        titlesData: FlTitlesData(
          show: !compact,
          topTitles: const AxisTitles(),
          rightTitles: const AxisTitles(),
          bottomTitles: AxisTitles(
            sideTitles: SideTitles(
              showTitles: true,
              reservedSize: 22,
              interval: maxX > 48 ? 24 : (maxX > 12 ? 6 : 2),
              getTitlesWidget: (v, meta) => Text(
                '${v.round()} h',
                style: Theme.of(context).textTheme.bodySmall,
              ),
            ),
          ),
          leftTitles: AxisTitles(
            sideTitles: SideTitles(
              showTitles: true,
              reservedSize: 40,
              getTitlesWidget: (v, meta) => Text(
                usePct ? '${v.round()} %' : fmtInt(v.round()),
                style: Theme.of(context).textTheme.bodySmall,
              ),
            ),
          ),
        ),
        lineTouchData: const LineTouchData(enabled: false),
        lineBarsData: [
          LineChartBarData(
            spots: spots,
            color: c.water,
            barWidth: 2,
            isCurved: false,
            dotData: const FlDotData(show: false),
          ),
          LineChartBarData(
            spots: waterSpots,
            color: Colors.transparent,
            barWidth: 0,
            dotData: FlDotData(
              show: true,
              getDotPainter: (spot, _, _, _) => FlDotCirclePainter(
                radius: 4,
                color: c.water,
                strokeColor: c.surface,
                strokeWidth: 2,
              ),
            ),
          ),
        ],
      ),
    );
  }
}

/// Small 24 h moisture card for the status screen.
class TrendCard extends StatelessWidget {
  const TrendCard({super.key, required this.repository, this.config});
  final HistoryRepository repository;
  final PotConfig? config;

  @override
  Widget build(BuildContext context) {
    final l = AppLocalizations.of(context);
    return ListenableBuilder(
      listenable: repository,
      builder: (context, _) {
        final window = chartWindow(
          repository.records,
          const Duration(hours: 24),
        );
        if (window.length < 2) return const SizedBox.shrink();
        return SectionCard(
          title: l.trendTitle,
          child: SizedBox(
            height: 80,
            child: MoistureChart(
              records: window,
              config: config,
              compact: true,
            ),
          ),
        );
      },
    );
  }
}
