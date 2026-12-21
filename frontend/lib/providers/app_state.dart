import 'package:flutter/material.dart';
import 'package:shared_preferences/shared_preferences.dart';

import '../models/models.dart';
import '../services/api_service.dart';

class AppState extends ChangeNotifier {
  final ApiService api;

  UserModel? currentUser;
  String? token;
  bool darkMode = false;
  bool notificationsEnabled = true;
  bool seenOnboarding = false;
  bool isLoading = false;
  String? errorMessage;

  DashboardStats stats = const DashboardStats();
  List<PetModel> pets = [];
  List<VaccinationModel> vaccinations = [];
  List<LostFoundReportModel> reports = [];
  List<AdoptionModel> adoptions = [];
  List<AnnouncementModel> announcements = [];
  List<NotificationModel> notifications = [];

  AppState({ApiService? api}) : api = api ?? ApiService();

  bool get isAuthenticated => currentUser != null && token != null;
  int get unreadNotificationsCount =>
      notifications.where((n) => !n.isRead).length;

  Future<void> initialize() async {
    final prefs = await SharedPreferences.getInstance();
    darkMode = prefs.getBool('dark_mode') ?? false;
    notificationsEnabled = prefs.getBool('notifications_enabled') ?? true;
    seenOnboarding = prefs.getBool('seen_onboarding') ?? false;
    token = prefs.getString('auth_token');
    if (token != null && token!.isNotEmpty) {
      api.setToken(token);
      try {
        final me = await api.get('/auth/me');
        currentUser = UserModel.fromJson(me['user']);
      } catch (_) {
        token = null;
        api.setToken(null);
        await prefs.remove('auth_token');
      }
    }
    notifyListeners();
  }

  Future<void> completeOnboarding() async {
    seenOnboarding = true;
    final prefs = await SharedPreferences.getInstance();
    await prefs.setBool('seen_onboarding', true);
    notifyListeners();
  }

  Future<void> toggleDarkMode(bool value) async {
    darkMode = value;
    final prefs = await SharedPreferences.getInstance();
    await prefs.setBool('dark_mode', value);
    notifyListeners();
  }

  Future<void> toggleNotifications(bool value) async {
    notificationsEnabled = value;
    final prefs = await SharedPreferences.getInstance();
    await prefs.setBool('notifications_enabled', value);
    notifyListeners();
  }

  Future<void> login(String email, String password) async {
    isLoading = true;
    errorMessage = null;
    notifyListeners();
    try {
      final res = await api.post('/auth/login', {
        'email': email.trim(),
        'password': password,
      });
      token = res['token'] as String;
      api.setToken(token);
      currentUser = UserModel.fromJson(res['user']);
      final prefs = await SharedPreferences.getInstance();
      await prefs.setString('auth_token', token!);
      await refreshAll();
    } catch (e) {
      errorMessage = e.toString();
      rethrow;
    } finally {
      isLoading = false;
      notifyListeners();
    }
  }

  Future<void> register({
    required String username,
    required String email,
    required String password,
    required String communityArea,
    bool shareConsent = false,
  }) async {
    isLoading = true;
    errorMessage = null;
    notifyListeners();
    try {
      final res = await api.post('/auth/register', {
        'username': username.trim(),
        'email': email.trim(),
        'password': password,
        'community_area': communityArea,
        'share_contact_consent': shareConsent,
      });
      token = res['token'] as String;
      api.setToken(token);
      currentUser = UserModel.fromJson(res['user']);
      final prefs = await SharedPreferences.getInstance();
      await prefs.setString('auth_token', token!);
      await refreshAll();
    } catch (e) {
      errorMessage = e.toString();
      rethrow;
    } finally {
      isLoading = false;
      notifyListeners();
    }
  }

  Future<void> logout() async {
    try {
      if (token != null) await api.post('/auth/logout', {});
    } catch (_) {}
    token = null;
    currentUser = null;
    api.setToken(null);
    notifications = [];
    final prefs = await SharedPreferences.getInstance();
    await prefs.remove('auth_token');
    notifyListeners();
  }

  Future<void> refreshAll() async {
    errorMessage = null;
    try {
      await Future.wait([
        fetchStats(),
        fetchPets(),
        fetchVaccinations(),
        fetchReports(),
        fetchAdoptions(),
        fetchAnnouncements(),
        if (isAuthenticated) fetchNotifications(),
      ]);
    } catch (e) {
      errorMessage = e.toString();
    }
    notifyListeners();
  }

  Future<void> fetchStats() async {
    final res = await api.get('/dashboard/stats');
    stats = DashboardStats.fromJson(res['stats'] ?? {});
  }

  Future<void> fetchPets({String search = '', String category = 'All', String area = 'All'}) async {
    final query = <String, String>{};
    if (search.isNotEmpty) query['search'] = search;
    if (category != 'All') query['category'] = category;
    if (area != 'All') query['area'] = area;
    final res = await api.get('/pets', query: query.isEmpty ? null : query);
    pets = ((res['pets'] ?? []) as List).map((e) => PetModel.fromJson(e)).toList();
    notifyListeners();
  }

  Future<PetModel> fetchPetDetails(int id) async {
    final res = await api.get('/pets/$id');
    return PetModel.fromJson(res['pet']);
  }

  Future<void> addPet(Map<String, dynamic> payload) async {
    await api.post('/pets', payload);
    await Future.wait([fetchPets(), fetchStats()]);
  }

  Future<void> updatePet(int id, Map<String, dynamic> payload) async {
    await api.put('/pets/$id', payload);
    await Future.wait([fetchPets(), fetchStats()]);
  }

  Future<void> deletePet(int id) async {
    await api.delete('/pets/$id');
    await Future.wait([fetchPets(), fetchStats()]);
  }

  Future<bool> toggleFavourite(int petId) async {
    final res = await api.post('/pets/$petId/favourite', {});
    await fetchPets();
    return res['is_favourite'] == true;
  }

  Future<void> fetchVaccinations({int? petId}) async {
    final res = await api.get(
      '/vaccinations',
      query: petId == null ? null : {'pet_id': petId.toString()},
    );
    vaccinations = ((res['vaccinations'] ?? []) as List)
        .map((e) => VaccinationModel.fromJson(e))
        .toList();
    notifyListeners();
  }

  Future<void> addVaccination(Map<String, dynamic> payload) async {
    await api.post('/vaccinations', payload);
    await Future.wait([fetchVaccinations(), fetchPets(), fetchStats()]);
  }

  Future<void> fetchReports({String type = 'all', String search = ''}) async {
    final query = <String, String>{};
    if (type != 'all') query['type'] = type;
    if (search.isNotEmpty) query['search'] = search;
    final res = await api.get('/reports', query: query.isEmpty ? null : query);
    reports = ((res['reports'] ?? []) as List)
        .map((e) => LostFoundReportModel.fromJson(e))
        .toList();
    notifyListeners();
  }

  Future<void> createReport(Map<String, dynamic> payload) async {
    await api.post('/reports', payload);
    await Future.wait([fetchReports(), fetchStats()]);
  }

  Future<void> updateReport(int id, Map<String, dynamic> payload) async {
    await api.put('/reports/$id', payload);
    await Future.wait([fetchReports(), fetchStats()]);
  }

  Future<void> fetchAdoptions({String status = 'all'}) async {
    final res = await api.get(
      '/adoptions',
      query: status == 'all' ? null : {'status': status},
    );
    adoptions = ((res['adoptions'] ?? []) as List)
        .map((e) => AdoptionModel.fromJson(e))
        .toList();
    notifyListeners();
  }

  Future<void> submitAdoption(Map<String, dynamic> payload) async {
    await api.post('/adoptions', payload);
    await Future.wait([fetchAdoptions(), fetchStats()]);
  }

  Future<void> enquireAdoption(int id, String message, String contact) async {
    await api.put('/adoptions/$id', {
      'enquiry_message': message,
      'preferred_contact': contact,
    });
    await fetchAdoptions();
  }

  Future<void> fetchAnnouncements() async {
    final res = await api.get('/announcements');
    announcements = ((res['announcements'] ?? []) as List)
        .map((e) => AnnouncementModel.fromJson(e))
        .toList();
    notifyListeners();
  }

  Future<void> postAnnouncement(Map<String, dynamic> payload) async {
    await api.post('/announcements', payload);
    await Future.wait([fetchAnnouncements(), fetchStats()]);
  }

  Future<void> fetchNotifications() async {
    if (!isAuthenticated) return;
    final res = await api.get('/notifications');
    notifications = ((res['notifications'] ?? []) as List)
        .map((e) => NotificationModel.fromJson(e))
        .toList();
    notifyListeners();
  }

  Future<void> markNotificationRead(int id) async {
    await api.put('/notifications/$id/read', {});
    await fetchNotifications();
  }
}
