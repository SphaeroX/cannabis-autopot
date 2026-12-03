import 'package:flutter/material.dart';

/// Domain colours from the approved design (docs/app-design.md, docs/design/system/tokens.json).
/// Widgets take colours from here or the ColorScheme, never hard-coded.
@immutable
class AutopotColors extends ThemeExtension<AutopotColors> {
  const AutopotColors({
    required this.canvas,
    required this.surface,
    required this.surfaceHigh,
    required this.border,
    required this.ink,
    required this.inkMuted,
    required this.onAccent,
    required this.leaf,
    required this.leafSoft,
    required this.water,
    required this.waterSoft,
    required this.sun,
    required this.sunSoft,
    required this.danger,
    required this.dangerSoft,
    required this.warning,
    required this.sim,
    required this.simSoft,
  });

  final Color canvas, surface, surfaceHigh, border, ink, inkMuted, onAccent;
  final Color leaf,
      leafSoft,
      water,
      waterSoft,
      sun,
      sunSoft,
      danger,
      dangerSoft,
      warning;
  final Color sim, simSoft;

  static const dark = AutopotColors(
    canvas: Color(0xff0d110e),
    surface: Color(0xff151b17),
    surfaceHigh: Color(0xff1d2520),
    border: Color(0xff27322b),
    ink: Color(0xffe7eee8),
    inkMuted: Color(0xff97a59c),
    onAccent: Color(0xff07210f),
    leaf: Color(0xff5fd97e),
    leafSoft: Color(0xff1b3a24),
    water: Color(0xff52b4ea),
    waterSoft: Color(0xff163245),
    sun: Color(0xfff4c552),
    sunSoft: Color(0xff3d3216),
    danger: Color(0xffff6b5e),
    dangerSoft: Color(0xff3f1d1a),
    warning: Color(0xfff5a524),
    sim: Color(0xffa98bfa),
    simSoft: Color(0xff2a2342),
  );

  static const light = AutopotColors(
    canvas: Color(0xfff3f6f2),
    surface: Color(0xffffffff),
    surfaceHigh: Color(0xffe8eee7),
    border: Color(0xffd5ded4),
    ink: Color(0xff14201a),
    inkMuted: Color(0xff56675c),
    onAccent: Color(0xffffffff),
    leaf: Color(0xff1a7a3b),
    leafSoft: Color(0xffdcf2e2),
    water: Color(0xff1670b0),
    waterSoft: Color(0xffddedf8),
    sun: Color(0xffa87a00),
    sunSoft: Color(0xfffaefcf),
    danger: Color(0xffb92b20),
    dangerSoft: Color(0xfffce4e1),
    warning: Color(0xff8f5900),
    sim: Color(0xff6a46d6),
    simSoft: Color(0xffece6fd),
  );

  static AutopotColors of(BuildContext context) =>
      Theme.of(context).extension<AutopotColors>() ?? dark;

  @override
  AutopotColors copyWith() => this;

  @override
  AutopotColors lerp(ThemeExtension<AutopotColors>? other, double t) =>
      t < 0.5 ? this : (other as AutopotColors? ?? this);
}

/// Font: Manrope per design; until the font files are bundled (docs/app-design.md) the
/// platform font is used with the same sizes and weights.
const String? kFontFamily = null;

ThemeData buildTheme(Brightness brightness) {
  final c = brightness == Brightness.dark
      ? AutopotColors.dark
      : AutopotColors.light;
  final scheme = ColorScheme(
    brightness: brightness,
    primary: c.leaf,
    onPrimary: c.onAccent,
    secondary: c.water,
    onSecondary: c.onAccent,
    error: c.danger,
    onError: c.onAccent,
    surface: c.surface,
    onSurface: c.ink,
    surfaceContainerHighest: c.surfaceHigh,
    outline: c.border,
    outlineVariant: c.border,
  );
  final text = TextTheme(
    displaySmall: TextStyle(
      fontSize: 44,
      height: 48 / 44,
      fontWeight: FontWeight.w800,
      color: c.ink,
      fontFeatures: const [FontFeature.tabularFigures()],
    ),
    titleLarge: TextStyle(
      fontSize: 22,
      height: 28 / 22,
      fontWeight: FontWeight.w700,
      color: c.ink,
    ),
    titleMedium: TextStyle(
      fontSize: 16,
      height: 22 / 16,
      fontWeight: FontWeight.w600,
      color: c.ink,
    ),
    bodyMedium: TextStyle(
      fontSize: 14,
      height: 20 / 14,
      fontWeight: FontWeight.w500,
      color: c.ink,
    ),
    bodySmall: TextStyle(
      fontSize: 12,
      height: 16 / 12,
      fontWeight: FontWeight.w500,
      color: c.inkMuted,
    ),
    labelSmall: TextStyle(
      fontSize: 11,
      height: 14 / 11,
      fontWeight: FontWeight.w700,
      letterSpacing: 0.8,
      color: c.inkMuted,
    ),
  );
  final buttonShape = WidgetStatePropertyAll<OutlinedBorder>(
    const StadiumBorder(),
  );
  return ThemeData(
    useMaterial3: true,
    brightness: brightness,
    colorScheme: scheme,
    scaffoldBackgroundColor: c.canvas,
    fontFamily: kFontFamily,
    textTheme: text,
    extensions: [c],
    cardTheme: CardThemeData(
      color: c.surface,
      elevation: 0,
      margin: EdgeInsets.zero,
      shape: RoundedRectangleBorder(
        borderRadius: BorderRadius.circular(16),
        side: BorderSide(color: c.border),
      ),
    ),
    appBarTheme: AppBarTheme(
      backgroundColor: c.canvas,
      foregroundColor: c.ink,
      elevation: 0,
      scrolledUnderElevation: 0,
    ),
    navigationBarTheme: NavigationBarThemeData(
      backgroundColor: c.surface,
      indicatorColor: c.leafSoft,
      elevation: 0,
    ),
    inputDecorationTheme: InputDecorationTheme(
      filled: true,
      fillColor: c.surfaceHigh,
      border: OutlineInputBorder(
        borderRadius: BorderRadius.circular(8),
        borderSide: BorderSide.none,
      ),
      focusedBorder: OutlineInputBorder(
        borderRadius: BorderRadius.circular(8),
        borderSide: BorderSide(color: c.leaf, width: 2),
      ),
      errorBorder: OutlineInputBorder(
        borderRadius: BorderRadius.circular(8),
        borderSide: BorderSide(color: c.danger),
      ),
    ),
    filledButtonTheme: FilledButtonThemeData(
      style: ButtonStyle(shape: buttonShape),
    ),
    outlinedButtonTheme: OutlinedButtonThemeData(
      style: ButtonStyle(shape: buttonShape),
    ),
    dividerTheme: DividerThemeData(color: c.border, thickness: 1, space: 1),
  );
}
