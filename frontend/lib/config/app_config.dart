import 'dart:io' show Platform;
import 'package:flutter/foundation.dart' show kDebugMode, kIsWeb;

class AppConfig {
  static const String appName = 'PAWVIA';
  static const String tagline = 'Community Pet Directory';
  static const String studentName = 'LOKESHSAN M L';
  static const String registerNumber = '2526J0856';
  static const String department = 'II B.Sc.IT – A';

  /// Override at build time using:
  ///   Localhost:  --dart-define=API_BASE_URL=http://localhost:8080/api
  ///   Production: --dart-define=API_BASE_URL=https://your-backend.onrender.com/api
  static const String _definedUrl = String.fromEnvironment('API_BASE_URL');

  /// True when a production web build was compiled without API_BASE_URL.
  static bool get isProductionWebUnconfigured =>
      kIsWeb && !kDebugMode && _definedUrl.trim().isEmpty;

  static String get baseUrl {
    final defined = _definedUrl.trim();
    if (defined.isNotEmpty) {
      return defined.endsWith('/')
          ? defined.substring(0, defined.length - 1)
          : defined;
    }
    if (kIsWeb) {
      if (kDebugMode) return 'http://127.0.0.1:8080/api';
      // Never silently point a deployed production web build at localhost.
      return '';
    }
    try {
      if (Platform.isAndroid) {
        // Android emulator maps host localhost to 10.0.2.2
        return 'http://10.0.2.2:8080/api';
      }
    } catch (_) {}
    return 'http://127.0.0.1:8080/api';
  }

  static const List<String> communityAreas = [
    'All',
    'Green Park',
    'Oakwood Avenue',
    'Maple Colony',
    'Lakeview Enclave',
    'Riverside Layout',
  ];

  static const List<String> petCategories = [
    'All',
    'Dog',
    'Cat',
    'Bird',
    'Rabbit',
    'Other',
  ];
}
