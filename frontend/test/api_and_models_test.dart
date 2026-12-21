import 'dart:convert';
import 'package:flutter_test/flutter_test.dart';
import 'package:http/http.dart' as http;
import 'package:http/testing.dart';
import 'package:pawvia/models/models.dart';
import 'package:pawvia/services/api_service.dart';

void main() {
  group('Models', () {
    test('PetModel formats ageLabel properly', () {
      final pet = PetModel.fromJson({
        'id': 1,
        'owner_id': 3,
        'name': 'Bruno',
        'category': 'Dog',
        'breed': 'Golden Retriever',
        'age_years': 2,
        'age_months': 4,
        'gender': 'Male',
        'community_area': 'Green Park',
        'vaccination_status': 'Vaccinated',
      });
      expect(pet.ageLabel, '2 yr 4 mo');
      expect(pet.name, 'Bruno');
    });

    test('DashboardStats parses JSON safely with defaults', () {
      final stats = DashboardStats.fromJson({'total_pets': 8, 'dogs_count': 3});
      expect(stats.totalPets, 8);
      expect(stats.dogsCount, 3);
      expect(stats.catsCount, 0);
    });
  });

  group('ApiService', () {
    test('sends Authorization Bearer token when set', () async {
      final mockClient = MockClient((request) async {
        expect(request.headers['Authorization'], 'Bearer test-token-123');
        return http.Response(jsonEncode({'success': true, 'pets': []}), 200);
      });

      final api = ApiService(client: mockClient, baseUrl: 'http://test.local/api');
      api.setToken('test-token-123');
      final res = await api.get('/pets');
      expect(res['success'], true);
    });

    test('throws ApiException on HTTP 401', () async {
      final mockClient = MockClient((_) async {
        return http.Response(jsonEncode({'success': false, 'error': 'Unauthorized'}), 401);
      });
      final api = ApiService(client: mockClient, baseUrl: 'http://test.local/api');
      expect(() => api.get('/admin/dashboard'), throwsA(isA<ApiException>()));
    });
  });
}
