import 'dart:async';
import 'dart:convert';
import 'package:http/http.dart' as http;

import '../config/app_config.dart';

class ApiException implements Exception {
  final String message;
  final int? statusCode;
  ApiException(this.message, {this.statusCode});

  @override
  String toString() => message;
}

class ApiService {
  final http.Client _client;
  final String baseUrl;
  final bool _hasCustomBaseUrl;
  String? _token;

  ApiService({http.Client? client, String? baseUrl})
      : _client = client ?? http.Client(),
        _hasCustomBaseUrl = baseUrl != null && baseUrl.isNotEmpty,
        baseUrl = _normalizeUrl(baseUrl ?? AppConfig.baseUrl);

  static String _normalizeUrl(String url) {
    final trimmed = url.trim();
    return trimmed.endsWith('/')
        ? trimmed.substring(0, trimmed.length - 1)
        : trimmed;
  }

  void setToken(String? token) => _token = token;
  String? get token => _token;

  void _ensureConfigured() {
    if (baseUrl.isEmpty ||
        (!_hasCustomBaseUrl && AppConfig.isProductionWebUnconfigured)) {
      throw ApiException(
        'Production API URL is not configured. Rebuild with '
        '--dart-define=API_BASE_URL=https://<your-cpp-backend>/api '
        'or set the GitHub repository variable PAWVIA_API_URL.',
      );
    }
  }

  Map<String, String> _headers() {
    final headers = <String, String>{'Content-Type': 'application/json'};
    if (_token != null && _token!.isNotEmpty) {
      headers['Authorization'] = 'Bearer $_token';
    }
    return headers;
  }

  Future<Map<String, dynamic>> _handle(Future<http.Response> request) async {
    try {
      final response = await request.timeout(const Duration(seconds: 15));
      Map<String, dynamic> data;
      try {
        data = jsonDecode(response.body) as Map<String, dynamic>;
      } catch (_) {
        throw ApiException(
          'Unexpected response from server (${response.statusCode}).',
          statusCode: response.statusCode,
        );
      }

      if (response.statusCode >= 200 && response.statusCode < 300) {
        return data;
      }
      throw ApiException(
        data['error']?.toString() ?? 'Request failed (${response.statusCode}).',
        statusCode: response.statusCode,
      );
    } on TimeoutException {
      throw ApiException('Server request timed out. Please check your connection.');
    } on http.ClientException {
      throw ApiException(
        'Cannot connect to PAWVIA server at $baseUrl. Please ensure the C++ backend is running and allows CORS.',
      );
    }
  }

  Future<Map<String, dynamic>> get(String path, {Map<String, String>? query}) {
    _ensureConfigured();
    final uri = Uri.parse('$baseUrl$path').replace(queryParameters: query);
    return _handle(_client.get(uri, headers: _headers()));
  }

  Future<Map<String, dynamic>> post(String path, Map<String, dynamic> body) {
    _ensureConfigured();
    final uri = Uri.parse('$baseUrl$path');
    return _handle(_client.post(uri, headers: _headers(), body: jsonEncode(body)));
  }

  Future<Map<String, dynamic>> put(String path, Map<String, dynamic> body) {
    _ensureConfigured();
    final uri = Uri.parse('$baseUrl$path');
    return _handle(_client.put(uri, headers: _headers(), body: jsonEncode(body)));
  }

  Future<Map<String, dynamic>> delete(String path) {
    _ensureConfigured();
    final uri = Uri.parse('$baseUrl$path');
    return _handle(_client.delete(uri, headers: _headers()));
  }
}
