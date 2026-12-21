import 'package:flutter/material.dart';
import 'package:provider/provider.dart';

import '../../config/app_config.dart';
import '../../providers/app_state.dart';

class SettingsScreen extends StatelessWidget {
  const SettingsScreen({super.key});

  @override
  Widget build(BuildContext context) {
    final state = context.watch<AppState>();
    return Scaffold(
      appBar: AppBar(title: const Text('Settings')),
      body: ListView(
        padding: const EdgeInsets.all(16),
        children: [
          Card(
            child: Column(
              children: [
                SwitchListTile(
                  secondary: const Icon(Icons.dark_mode_outlined),
                  title: const Text('Dark Mode'),
                  subtitle: const Text('Switch between light warm and dark forest theme'),
                  value: state.darkMode,
                  onChanged: state.toggleDarkMode,
                ),
                const Divider(height: 1),
                SwitchListTile(
                  secondary: const Icon(Icons.notifications_outlined),
                  title: const Text('Vaccination & Alert Notifications'),
                  value: state.notificationsEnabled,
                  onChanged: state.toggleNotifications,
                ),
              ],
            ),
          ),
          const SizedBox(height: 14),
          Card(
            child: Column(
              children: [
                ListTile(
                  leading: const Icon(Icons.info_outline),
                  title: const Text('About PAWVIA'),
                  subtitle: Text(
                    'Community Pet Directory v1.0.0\n'
                    'Student: ${AppConfig.studentName} (${AppConfig.registerNumber})\n'
                    'Department: ${AppConfig.department}',
                  ),
                ),
                const Divider(height: 1),
                const ListTile(
                  leading: Icon(Icons.privacy_tip_outlined),
                  title: Text('Privacy & Security'),
                  subtitle: Text(
                    'Passwords are protected with salted PBKDF2-SHA256 hashing on the C++17 backend. '
                    'Contact information is only shown when explicit consent is enabled.',
                  ),
                ),
                const Divider(height: 1),
                ListTile(
                  leading: const Icon(Icons.dns_outlined),
                  title: const Text('Backend Endpoint'),
                  subtitle: Text(
                    AppConfig.baseUrl.isEmpty
                        ? 'Not configured (set PAWVIA_API_URL for production)'
                        : AppConfig.baseUrl,
                  ),
                ),
              ],
            ),
          ),
        ],
      ),
    );
  }
}
