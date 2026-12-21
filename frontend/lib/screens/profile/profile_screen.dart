import 'package:flutter/material.dart';
import 'package:provider/provider.dart';

import '../../providers/app_state.dart';
import '../../theme/app_theme.dart';
import '../../widgets/common_widgets.dart';
import '../admin/admin_dashboard_screen.dart';
import '../authentication/login_screen.dart';
import 'settings_screen.dart';

class ProfileScreen extends StatelessWidget {
  const ProfileScreen({super.key});

  @override
  Widget build(BuildContext context) {
    final state = context.watch<AppState>();
    final user = state.currentUser;

    if (user == null) {
      return Scaffold(
        appBar: AppBar(title: const Text('Profile', style: TextStyle(fontWeight: FontWeight.w800))),
        body: EmptyStateCard(
          icon: Icons.person_outline_rounded,
          title: 'Sign in to PAWVIA',
          subtitle: 'Access your pets, reports, enquiries, and vaccination reminders.',
          action: ElevatedButton(
            onPressed: () => Navigator.of(context).pushReplacement(
              MaterialPageRoute(builder: (_) => const LoginScreen()),
            ),
            child: const Text('Go to Login'),
          ),
        ),
      );
    }

    final myPets = state.pets.where((p) => p.ownerId == user.id).toList();
    final myReports = state.reports.where((r) => r.reporterId == user.id).toList();

    return Scaffold(
      appBar: AppBar(
        title: const Text('Profile', style: TextStyle(fontWeight: FontWeight.w800)),
        actions: [
          IconButton(
            icon: const Icon(Icons.settings_outlined),
            onPressed: () => Navigator.of(context).push(
              MaterialPageRoute(builder: (_) => const SettingsScreen()),
            ),
          ),
        ],
      ),
      body: ListView(
        padding: const EdgeInsets.all(16),
        children: [
          Card(
            child: Padding(
              padding: const EdgeInsets.all(20),
              child: Row(
                children: [
                  CircleAvatar(
                    radius: 32,
                    backgroundColor: PawviaColors.cream,
                    child: Text(
                      user.username.isNotEmpty ? user.username[0].toUpperCase() : 'U',
                      style: const TextStyle(
                        fontSize: 26,
                        fontWeight: FontWeight.w800,
                        color: PawviaColors.forestGreen,
                      ),
                    ),
                  ),
                  const SizedBox(width: 16),
                  Expanded(
                    child: Column(
                      crossAxisAlignment: CrossAxisAlignment.start,
                      children: [
                        Text(user.username, style: const TextStyle(fontSize: 19, fontWeight: FontWeight.w800)),
                        Text(user.email, style: const TextStyle(color: PawviaColors.mutedText, fontSize: 13)),
                        const SizedBox(height: 6),
                        Wrap(
                          spacing: 6,
                          children: [
                            StatusBadge(label: user.role.toUpperCase(), color: PawviaColors.forestGreen),
                            StatusBadge(label: user.communityArea, color: PawviaColors.softOrange),
                          ],
                        ),
                      ],
                    ),
                  ),
                ],
              ),
            ),
          ),
          const SizedBox(height: 16),
          Row(
            children: [
              Expanded(
                child: Card(
                  child: Padding(
                    padding: const EdgeInsets.all(16),
                    child: Column(
                      children: [
                        Text('${myPets.length}', style: const TextStyle(fontSize: 22, fontWeight: FontWeight.w800)),
                        const Text('My Pets', style: TextStyle(fontSize: 12, color: PawviaColors.mutedText)),
                      ],
                    ),
                  ),
                ),
              ),
              const SizedBox(width: 12),
              Expanded(
                child: Card(
                  child: Padding(
                    padding: const EdgeInsets.all(16),
                    child: Column(
                      children: [
                        Text('${myReports.length}', style: const TextStyle(fontSize: 22, fontWeight: FontWeight.w800)),
                        const Text('My Reports', style: TextStyle(fontSize: 12, color: PawviaColors.mutedText)),
                      ],
                    ),
                  ),
                ),
              ),
            ],
          ),
          const SizedBox(height: 16),
          if (user.isAdmin)
            Card(
              margin: const EdgeInsets.only(bottom: 10),
              child: ListTile(
                leading: const Icon(Icons.admin_panel_settings_rounded, color: PawviaColors.forestGreen),
                title: const Text('Admin Dashboard', style: TextStyle(fontWeight: FontWeight.w700)),
                subtitle: const Text('Manage users, reports, adoptions, and backups'),
                trailing: const Icon(Icons.chevron_right),
                onTap: () => Navigator.of(context).push(
                  MaterialPageRoute(builder: (_) => const AdminDashboardScreen()),
                ),
              ),
            ),
          Card(
            child: Column(
              children: [
                ListTile(
                  leading: const Icon(Icons.settings_outlined),
                  title: const Text('Settings & Privacy'),
                  trailing: const Icon(Icons.chevron_right),
                  onTap: () => Navigator.of(context).push(
                    MaterialPageRoute(builder: (_) => const SettingsScreen()),
                  ),
                ),
                const Divider(height: 1),
                ListTile(
                  leading: const Icon(Icons.logout_rounded, color: PawviaColors.danger),
                  title: const Text('Logout', style: TextStyle(color: PawviaColors.danger, fontWeight: FontWeight.w600)),
                  onTap: () async {
                    await state.logout();
                    if (context.mounted) {
                      Navigator.of(context).pushAndRemoveUntil(
                        MaterialPageRoute(builder: (_) => const LoginScreen()),
                        (_) => false,
                      );
                    }
                  },
                ),
              ],
            ),
          ),
        ],
      ),
    );
  }
}
