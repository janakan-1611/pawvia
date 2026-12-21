import 'package:flutter/material.dart';
import 'package:provider/provider.dart';

import '../../providers/app_state.dart';
import '../../theme/app_theme.dart';
import '../../widgets/common_widgets.dart';

class NotificationsScreen extends StatelessWidget {
  const NotificationsScreen({super.key});

  @override
  Widget build(BuildContext context) {
    final state = context.watch<AppState>();
    return Scaffold(
      appBar: AppBar(title: const Text('Notification Centre')),
      body: !state.isAuthenticated
          ? const EmptyStateCard(
              icon: Icons.lock_outline,
              title: 'Sign in required',
              subtitle: 'Log in to view personal vaccination reminders and community alerts.',
            )
          : state.notifications.isEmpty
              ? const EmptyStateCard(
                  icon: Icons.notifications_none,
                  title: 'All caught up',
                  subtitle: 'No new notifications right now.',
                )
              : ListView.separated(
                  padding: const EdgeInsets.all(16),
                  itemCount: state.notifications.length,
                  separatorBuilder: (_, __) => const SizedBox(height: 10),
                  itemBuilder: (_, i) {
                    final n = state.notifications[i];
                    return Card(
                      color: n.isRead ? null : PawviaColors.cream.withValues(alpha: 0.65),
                      child: ListTile(
                        leading: Icon(
                          n.type.contains('vaccination')
                              ? Icons.vaccines_rounded
                              : Icons.notifications_active_rounded,
                          color: n.type.contains('overdue')
                              ? PawviaColors.danger
                              : PawviaColors.forestGreen,
                        ),
                        title: Text(n.title, style: const TextStyle(fontWeight: FontWeight.w700)),
                        subtitle: Text(n.message),
                        trailing: n.isRead
                            ? const Icon(Icons.done_all, size: 18, color: PawviaColors.mutedText)
                            : TextButton(
                                onPressed: () => state.markNotificationRead(n.id),
                                child: const Text('Read'),
                              ),
                      ),
                    );
                  },
                ),
    );
  }
}
