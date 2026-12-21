import 'package:flutter/material.dart';
import 'package:provider/provider.dart';

import '../../providers/app_state.dart';
import '../../theme/app_theme.dart';
import '../../widgets/common_widgets.dart';

class AdminDashboardScreen extends StatefulWidget {
  const AdminDashboardScreen({super.key});

  @override
  State<AdminDashboardScreen> createState() => _AdminDashboardScreenState();
}

class _AdminDashboardScreenState extends State<AdminDashboardScreen> {
  Map<String, dynamic> _stats = {};
  List<dynamic> _users = [];
  List<dynamic> _reports = [];
  List<dynamic> _adoptions = [];
  bool _loading = true;
  String? _error;

  @override
  void initState() {
    super.initState();
    _load();
  }

  Future<void> _load() async {
    setState(() {
      _loading = true;
      _error = null;
    });
    try {
      final api = context.read<AppState>().api;
      final dash = await api.get('/admin/dashboard');
      final usr = await api.get('/admin/users');
      final rep = await api.get('/admin/reports');
      if (mounted) {
        setState(() {
          _stats = Map<String, dynamic>.from(dash['dashboard'] ?? {});
          _users = (usr['users'] ?? []) as List;
          _reports = (rep['reports'] ?? []) as List;
          _adoptions = (rep['adoptions'] ?? []) as List;
        });
      }
    } catch (e) {
      if (mounted) setState(() => _error = e.toString());
    } finally {
      if (mounted) setState(() => _loading = false);
    }
  }

  Future<void> _runBackup() async {
    try {
      final res = await context.read<AppState>().api.post('/admin/backup', {});
      if (mounted) showPawviaSnack(context, 'Backup saved: ${res['backup_path']}');
    } catch (e) {
      if (mounted) showPawviaSnack(context, e.toString(), isError: true);
    }
  }

  Future<void> _moderateReport(int id, String status) async {
    try {
      await context.read<AppState>().api.put('/reports/$id', {
        'status': status,
        'moderator_verified': status == 'verified',
      });
      await _load();
      if (mounted) showPawviaSnack(context, 'Report marked as $status.');
    } catch (e) {
      if (mounted) showPawviaSnack(context, e.toString(), isError: true);
    }
  }

  Future<void> _moderateAdoption(int id, String status) async {
    try {
      await context.read<AppState>().api.put('/adoptions/$id', {'status': status});
      await _load();
      if (mounted) showPawviaSnack(context, 'Adoption listing updated to $status.');
    } catch (e) {
      if (mounted) showPawviaSnack(context, e.toString(), isError: true);
    }
  }

  @override
  Widget build(BuildContext context) {
    return Scaffold(
      appBar: AppBar(
        title: const Text('Admin Dashboard'),
        actions: [
          IconButton(icon: const Icon(Icons.backup_outlined), tooltip: 'Backup DB', onPressed: _runBackup),
          IconButton(icon: const Icon(Icons.refresh), onPressed: _load),
        ],
      ),
      body: _loading
          ? const Center(child: CircularProgressIndicator())
          : _error != null
              ? EmptyStateCard(icon: Icons.error_outline, title: 'Unable to load admin data', subtitle: _error!)
              : ListView(
                  padding: const EdgeInsets.all(16),
                  children: [
                    Wrap(
                      spacing: 10,
                      runSpacing: 10,
                      children: [
                        _chipStat('Users', _stats['total_users']),
                        _chipStat('Pets', _stats['total_pets']),
                        _chipStat('Pending Reports', _stats['pending_reports']),
                        _chipStat('Pending Adoptions', _stats['pending_adoptions']),
                        _chipStat('Overdue Vaccines', _stats['overdue_vaccinations']),
                      ],
                    ),
                    const SizedBox(height: 20),
                    const Text('Lost & Found Moderation', style: TextStyle(fontSize: 16, fontWeight: FontWeight.w800)),
                    const SizedBox(height: 8),
                    ..._reports.map(
                      (r) => Card(
                        margin: const EdgeInsets.only(bottom: 8),
                        child: ListTile(
                          title: Text('${r['pet_name']} (${r['report_type']})'),
                          subtitle: Text('${r['last_seen_area']} · Status: ${r['status']}'),
                          trailing: Row(
                            mainAxisSize: MainAxisSize.min,
                            children: [
                              IconButton(
                                icon: const Icon(Icons.check_circle, color: PawviaColors.success),
                                onPressed: () => _moderateReport(r['id'], 'verified'),
                              ),
                              IconButton(
                                icon: const Icon(Icons.cancel, color: PawviaColors.danger),
                                onPressed: () => _moderateReport(r['id'], 'rejected'),
                              ),
                            ],
                          ),
                        ),
                      ),
                    ),
                    const SizedBox(height: 16),
                    const Text('Adoption Approvals', style: TextStyle(fontSize: 16, fontWeight: FontWeight.w800)),
                    const SizedBox(height: 8),
                    ..._adoptions.map(
                      (a) => Card(
                        margin: const EdgeInsets.only(bottom: 8),
                        child: ListTile(
                          title: Text('${a['pet_name']} · ${a['breed']}'),
                          subtitle: Text('Status: ${a['status']} · By ${a['posted_by_name']}'),
                          trailing: a['status'] == 'pending_approval'
                              ? Row(
                                  mainAxisSize: MainAxisSize.min,
                                  children: [
                                    IconButton(
                                      icon: const Icon(Icons.check_circle, color: PawviaColors.success),
                                      onPressed: () => _moderateAdoption(a['id'], 'available'),
                                    ),
                                    IconButton(
                                      icon: const Icon(Icons.cancel, color: PawviaColors.danger),
                                      onPressed: () => _moderateAdoption(a['id'], 'rejected'),
                                    ),
                                  ],
                                )
                              : StatusBadge(label: '${a['status']}', color: PawviaColors.forestGreen),
                        ),
                      ),
                    ),
                    const SizedBox(height: 16),
                    Text('Registered Users (${_users.length})',
                        style: const TextStyle(fontSize: 16, fontWeight: FontWeight.w800)),
                    const SizedBox(height: 8),
                    ..._users.map(
                      (u) => Card(
                        margin: const EdgeInsets.only(bottom: 8),
                        child: ListTile(
                          title: Text('${u['username']} (${u['role']})'),
                          subtitle: Text('${u['email']} · ${u['pet_count']} pets'),
                        ),
                      ),
                    ),
                  ],
                ),
    );
  }

  Widget _chipStat(String label, dynamic value) {
    return Chip(
      backgroundColor: PawviaColors.cream,
      label: Text('$label: ${value ?? 0}', style: const TextStyle(fontWeight: FontWeight.w700)),
    );
  }
}
