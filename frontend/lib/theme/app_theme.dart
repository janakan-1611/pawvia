import 'package:flutter/material.dart';
import 'package:google_fonts/google_fonts.dart';

class PawviaColors {
  static const Color forestGreen = Color(0xFF1F5A3D);
  static const Color forestGreenLight = Color(0xFF2E7D54);
  static const Color cream = Color(0xFFF6EFE2);
  static const Color warmWhite = Color(0xFFFCFBF7);
  static const Color softOrange = Color(0xFFF2994A);
  static const Color softOrangeLight = Color(0xFFFFEFE0);
  static const Color charcoal = Color(0xFF1F2A24);
  static const Color mutedText = Color(0xFF64726A);
  static const Color danger = Color(0xFFC84B31);
  static const Color success = Color(0xFF2D8A57);
  static const Color warning = Color(0xFFD9822B);

  // Dark theme surfaces
  static const Color darkBg = Color(0xFF111915);
  static const Color darkSurface = Color(0xFF1B2721);
  static const Color darkCard = Color(0xFF22312A);
}

class AppTheme {
  static ThemeData lightTheme() {
    final baseText = GoogleFonts.plusJakartaSansTextTheme();
    final scheme = ColorScheme.fromSeed(
      seedColor: PawviaColors.forestGreen,
      primary: PawviaColors.forestGreen,
      secondary: PawviaColors.softOrange,
      surface: Colors.white,
      error: PawviaColors.danger,
      brightness: Brightness.light,
    );

    return ThemeData(
      useMaterial3: true,
      colorScheme: scheme,
      scaffoldBackgroundColor: PawviaColors.warmWhite,
      textTheme: baseText.apply(
        bodyColor: PawviaColors.charcoal,
        displayColor: PawviaColors.charcoal,
      ),
      appBarTheme: const AppBarTheme(
        backgroundColor: PawviaColors.warmWhite,
        foregroundColor: PawviaColors.charcoal,
        elevation: 0,
        scrolledUnderElevation: 0.5,
        centerTitle: false,
      ),
      cardTheme: CardThemeData(
        color: Colors.white,
        elevation: 0,
        shape: RoundedRectangleBorder(
          borderRadius: BorderRadius.circular(20),
          side: const BorderSide(color: Color(0xFFEDE8DC)),
        ),
        margin: EdgeInsets.zero,
      ),
      inputDecorationTheme: InputDecorationTheme(
        filled: true,
        fillColor: Colors.white,
        contentPadding: const EdgeInsets.symmetric(horizontal: 16, vertical: 14),
        border: OutlineInputBorder(
          borderRadius: BorderRadius.circular(14),
          borderSide: const BorderSide(color: Color(0xFFE0DACB)),
        ),
        enabledBorder: OutlineInputBorder(
          borderRadius: BorderRadius.circular(14),
          borderSide: const BorderSide(color: Color(0xFFE0DACB)),
        ),
        focusedBorder: OutlineInputBorder(
          borderRadius: BorderRadius.circular(14),
          borderSide: const BorderSide(color: PawviaColors.forestGreen, width: 1.6),
        ),
      ),
      elevatedButtonTheme: ElevatedButtonThemeData(
        style: ElevatedButton.styleFrom(
          backgroundColor: PawviaColors.forestGreen,
          foregroundColor: Colors.white,
          elevation: 0,
          padding: const EdgeInsets.symmetric(horizontal: 22, vertical: 14),
          shape: RoundedRectangleBorder(borderRadius: BorderRadius.circular(14)),
          textStyle: const TextStyle(fontWeight: FontWeight.w600, fontSize: 15),
        ),
      ),
      floatingActionButtonTheme: const FloatingActionButtonThemeData(
        backgroundColor: PawviaColors.softOrange,
        foregroundColor: Colors.white,
        elevation: 3,
      ),
      navigationBarTheme: NavigationBarThemeData(
        backgroundColor: Colors.white,
        indicatorColor: PawviaColors.cream,
        labelTextStyle: WidgetStateProperty.resolveWith((states) {
          final selected = states.contains(WidgetState.selected);
          return TextStyle(
            fontSize: 12,
            fontWeight: selected ? FontWeight.w700 : FontWeight.w500,
            color: selected ? PawviaColors.forestGreen : PawviaColors.mutedText,
          );
        }),
        iconTheme: WidgetStateProperty.resolveWith((states) {
          final selected = states.contains(WidgetState.selected);
          return IconThemeData(
            color: selected ? PawviaColors.forestGreen : PawviaColors.mutedText,
          );
        }),
      ),
    );
  }

  static ThemeData darkTheme() {
    final baseText = GoogleFonts.plusJakartaSansTextTheme(ThemeData.dark().textTheme);
    final scheme = ColorScheme.fromSeed(
      seedColor: PawviaColors.forestGreenLight,
      primary: const Color(0xFF53B483),
      secondary: PawviaColors.softOrange,
      surface: PawviaColors.darkSurface,
      error: const Color(0xFFEB6B54),
      brightness: Brightness.dark,
    );

    return ThemeData(
      useMaterial3: true,
      colorScheme: scheme,
      scaffoldBackgroundColor: PawviaColors.darkBg,
      textTheme: baseText,
      appBarTheme: const AppBarTheme(
        backgroundColor: PawviaColors.darkBg,
        foregroundColor: Colors.white,
        elevation: 0,
      ),
      cardTheme: CardThemeData(
        color: PawviaColors.darkCard,
        elevation: 0,
        shape: RoundedRectangleBorder(
          borderRadius: BorderRadius.circular(20),
          side: const BorderSide(color: Color(0xFF2E4238)),
        ),
        margin: EdgeInsets.zero,
      ),
      inputDecorationTheme: InputDecorationTheme(
        filled: true,
        fillColor: PawviaColors.darkSurface,
        border: OutlineInputBorder(
          borderRadius: BorderRadius.circular(14),
          borderSide: const BorderSide(color: Color(0xFF334A3F)),
        ),
      ),
      elevatedButtonTheme: ElevatedButtonThemeData(
        style: ElevatedButton.styleFrom(
          backgroundColor: const Color(0xFF53B483),
          foregroundColor: PawviaColors.darkBg,
          padding: const EdgeInsets.symmetric(horizontal: 22, vertical: 14),
          shape: RoundedRectangleBorder(borderRadius: BorderRadius.circular(14)),
          textStyle: const TextStyle(fontWeight: FontWeight.w700, fontSize: 15),
        ),
      ),
      navigationBarTheme: const NavigationBarThemeData(
        backgroundColor: PawviaColors.darkSurface,
        indicatorColor: Color(0xFF2D483A),
      ),
    );
  }
}
