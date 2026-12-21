import 'package:flutter/material.dart';
import 'package:provider/provider.dart';

import '../../providers/app_state.dart';
import '../../theme/app_theme.dart';
import '../../widgets/common_widgets.dart';
import '../adoption/adoption_screen.dart';
import '../vaccination/vaccination_screen.dart';
import 'notifications_screen.dart';

class CommunityScreen extends StatelessWidget {
  const CommunityScreen({super.key});

  void _openPostAnnouncement(BuildContext context) {
    final state = context.read<AppState>();
    final titleCtrl = TextEditingController();
    final contentCtrl = TextEditingController();
    final dateCtrl = TextEditingController();
    String category = 'notice';

    showDialog(
      context: context,
      builder: (_) => AlertDialog(
        title: const Text('Post Announcement'),
        content: SingleChildScrollView(
          child: Column(
            mainAxisSize: MainAxisSize.min,
            children: [
              TextField(controller: titleCtrl, decoration: const InputDecoration(labelText: 'Title *')),
              const SizedBox(height: 10),
              DropdownButtonFormField<String>(
                initialValue: category,
                decoration: const InputDecoration(labelText: 'Category'),
                items: const [
                  'notice',
                  'awareness',
                  'vaccination_camp',
                  'event',
                  'admin',
                ]
                    .map((c) => DropdownMenuItem(value: c, child: Text(c.replaceAll('_', ' '))))
                    .toList(),
                onChanged: (v) => category = v ?? 'notice',
              ),
              const SizedBox(height: 10),
              TextField(
                controller: contentCtrl,
                maxLines: 3,
                decoration: const InputDecoration(labelText: 'Content *'),
              ),
              const SizedBox(height: 10),
              TextField(
                controller: dateCtrl,
                decoration: const InputDecoration(labelText: 'Event Date (YYYY-MM-DD, optional)'),
              ),
            ],
          ),
        ),
        actions: [
          TextButton(onPressed: () => Navigator.pop(context), child: const Text('Cancel')),
          ElevatedButton(
            onPressed: () async {
              try {
                await state.postAnnouncement({
                  'title': titleCtrl.text.trim(),
                  'category': category,
                  'content': contentCtrl.text.trim(),
                  'event_date': dateCtrl.text.trim(),
                });
                if (context.mounted) {
                  Navigator.pop(context);
                  showPawviaSnack(context, 'Announcement published!');
                }
              } catch (e) {
                if (context.mounted) showPawviaSnack(context, e.toString(), isError: true);
              }
            },
            child: const Text('Publish'),
          ),
        ],
      ),
    );
  }

  @override
  Widget build(BuildContext context) {
    final state = context.watch<AppState>();
    final isMod = state.currentUser?.isModeratorOrAdmin == true;

    return Scaffold(
      appBar: AppBar(
        title: const Text('Community', style: TextStyle(fontWeight: FontWeight.w800)),
        actions: [
          IconButton(
            icon: const Icon(Icons.notifications_outlined),
            onPressed: () => Navigator.of(context).push(
              MaterialPageRoute(builder: (_) => const NotificationsScreen()),
            ),
          ),
        ],
      ),
      floatingActionButton: isMod
          ? FloatingActionButton.extended(
              onPressed: () => _openPostAnnouncement(context),
              icon: const Icon(Icons.campaign_outlined),
              label: const Text('Announce'),
            )
          : null,
      body: RefreshIndicator(
        onRefresh: state.fetchAnnouncements,
        child: ListView(
          padding: const EdgeInsets.fromLTRB(16, 8, 16, 90),
          children: [
            Row(
              children: [
                Expanded(
                  child: _CommunityTile(
                    icon: Icons.favorite_rounded,
                    color: PawviaColors.softOrange,
                    title: 'Adoptions',
                    subtitle: '${state.stats.availableAdoptions} available',
                    onTap: () => Navigator.of(context).push(
                      MaterialPageRoute(builder: (_) => const AdoptionScreen()),
                    ),
                  ),
                ),
                const SizedBox(width: 12),
                Expanded(
                  child: _CommunityTile(
                    icon: Icons.vaccines_rounded,
                    color: PawviaColors.forestGreen,
                    title: 'Vaccinations',
                    subtitle: '${state.stats.overdueVaccinations} overdue',
                    onTap: () => Navigator.of(context).push(
                      MaterialPageRoute(builder: (_) => const VaccinationScreen()),
                    ),
                  ),
                ),
              ],
            ),
            const SizedBox(height: 20),
            Text(
              'Announcements & Events',
              style: Theme.of(context).textTheme.titleMedium?.copyWith(fontWeight: FontWeight.w800),
            ),
            const SizedBox(height: 10),
            if (state.announcements.isEmpty)
              const EmptyStateCard(
                icon: Icons.campaign_outlined,
                title: 'No announcements yet',
                subtitle: 'Vaccination camps and community notices will appear here.',
              )
            else
              ...state.announcements.map(
                (a) => Card(
                  margin: const EdgeInsets.only(bottom: 12),
                  child: Padding(
                    padding: const EdgeInsets.all(16),
                    child: Column(
                      crossAxisAlignment: CrossAxisAlignment.start,
                      children: [
                        Row(
                          children: [
                            StatusBadge(
                              label: a.category.replaceAll('_', ' ').toUpperCase(),
                              color: a.isPinned ? PawviaColors.softOrange : PawviaColors.forestGreen,
                            ),
                            const Spacer(),
                            if (a.isPinned)
                              const Icon(Icons.push_pin_rounded, size: 16, color: PawviaColors.softOrange),
                          ],
                        ),
                        const SizedBox(height: 8),
                        Text(a.title, style: const TextStyle(fontSize: 16, fontWeight: FontWeight.w800)),
                        const SizedBox(height: 6),
                        Text(a.content, style: const TextStyle(fontSize: 13.5, height: 1.4)),
                        const SizedBox(height: 10),
                        Text(
                          '${a.communityArea}${a.eventDate.isNotEmpty ? ' · Event: ${a.eventDate}' : ''} · By ${a.authorName}',
                          style: const TextStyle(fontSize: 11.5, color: PawviaColors.mutedText),
                        ),
                      ],
                    ),
                  ),
                ),
              ),
          ],
        ),
      ),
    );
  }
}

class _CommunityTile extends StatelessWidget {
  final IconData icon;
  final Color color;
  final String title;
  final String subtitle;
  final VoidCallback onTap;

  const _CommunityTile({
    required this.icon,
    required this.color,
    required this.title,
    required this.subtitle,
    required this.onTap,
  });

  @override
  Widget build(BuildContext context) {
    return Card(
      child: InkWell(
        borderRadius: BorderRadius.circular(20),
        onTap: onTap,
        child: Padding(
          padding: const EdgeInsets.all(16),
          child: Column(
            crossAxisAlignment: CrossAxisAlignment.start,
            children: [
              Container(
                padding: const EdgeInsets.all(10),
                decoration: BoxDecoration(
                  color: color.withValues(alpha: 0.14),
                  borderRadius: BorderRadius.circular(12),
                ),
                child: Icon(icon, color: color),
              ),
              const SizedBox(height: 12),
              Text(title, style: const TextStyle(fontWeight: FontWeight.w800, fontSize: 15)),
              Text(subtitle, style: const TextStyle(fontSize: 12, color: PawviaColors.mutedText)),
            ],
          ),
        ),
      ),
    );
  }
}
