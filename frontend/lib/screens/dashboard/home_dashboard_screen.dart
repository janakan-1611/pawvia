import 'package:flutter/material.dart';
import 'package:provider/provider.dart';

import '../../models/models.dart';
import '../../providers/app_state.dart';
import '../../theme/app_theme.dart';
import '../../widgets/common_widgets.dart';
import '../adoption/adoption_screen.dart';
import '../community/notifications_screen.dart';
import '../pets/pet_form_screen.dart';
import '../pets/pet_profile_screen.dart';
import '../vaccination/vaccination_screen.dart';

class HomeDashboardScreen extends StatelessWidget {
  final ValueChanged<int> onNavigateTab;
  const HomeDashboardScreen({super.key, required this.onNavigateTab});

  @override
  Widget build(BuildContext context) {
    final state = context.watch<AppState>();
    final stats = state.stats;
    final lostAlerts = state.reports
        .where((r) => r.reportType == 'lost' && (r.status == 'open' || r.status == 'verified'))
        .take(3)
        .toList();
    final latestAnnouncements = state.announcements.take(3).toList();
    final recentPets = state.pets.take(5).toList();

    return Scaffold(
      appBar: AppBar(
        title: Row(
          children: [
            Container(
              padding: const EdgeInsets.all(7),
              decoration: BoxDecoration(
                color: PawviaColors.forestGreen,
                borderRadius: BorderRadius.circular(10),
              ),
              child: const Icon(Icons.pets_rounded, color: PawviaColors.cream, size: 18),
            ),
            const SizedBox(width: 10),
            const Text('PAWVIA', style: TextStyle(fontWeight: FontWeight.w800, letterSpacing: 1)),
          ],
        ),
        actions: [
          Stack(
            alignment: Alignment.center,
            children: [
              IconButton(
                icon: const Icon(Icons.notifications_outlined),
                onPressed: () => Navigator.of(context).push(
                  MaterialPageRoute(builder: (_) => const NotificationsScreen()),
                ),
              ),
              if (state.unreadNotificationsCount > 0)
                Positioned(
                  right: 10,
                  top: 10,
                  child: Container(
                    padding: const EdgeInsets.all(4),
                    decoration: const BoxDecoration(
                      color: PawviaColors.softOrange,
                      shape: BoxShape.circle,
                    ),
                    child: Text(
                      '${state.unreadNotificationsCount}',
                      style: const TextStyle(color: Colors.white, fontSize: 9, fontWeight: FontWeight.bold),
                    ),
                  ),
                ),
            ],
          ),
          Padding(
            padding: const EdgeInsets.only(right: 12),
            child: GestureDetector(
              onTap: () => onNavigateTab(4),
              child: CircleAvatar(
                radius: 17,
                backgroundColor: PawviaColors.cream,
                child: Text(
                  state.currentUser != null && state.currentUser!.username.isNotEmpty
                      ? state.currentUser!.username[0].toUpperCase()
                      : 'G',
                  style: const TextStyle(
                    color: PawviaColors.forestGreen,
                    fontWeight: FontWeight.bold,
                  ),
                ),
              ),
            ),
          ),
        ],
      ),
      body: RefreshIndicator(
        onRefresh: state.refreshAll,
        child: ListView(
          padding: const EdgeInsets.fromLTRB(16, 8, 16, 28),
          children: [
            // Welcome banner
            Container(
              padding: const EdgeInsets.all(20),
              decoration: BoxDecoration(
                gradient: const LinearGradient(
                  colors: [PawviaColors.forestGreen, PawviaColors.forestGreenLight],
                  begin: Alignment.topLeft,
                  end: Alignment.bottomRight,
                ),
                borderRadius: BorderRadius.circular(24),
              ),
              child: Row(
                children: [
                  Expanded(
                    child: Column(
                      crossAxisAlignment: CrossAxisAlignment.start,
                      children: [
                        Text(
                          'Hello, ${state.currentUser?.username.split(' ').first ?? 'Neighbour'} 👋',
                          style: const TextStyle(
                            color: PawviaColors.cream,
                            fontSize: 22,
                            fontWeight: FontWeight.w800,
                          ),
                        ),
                        const SizedBox(height: 6),
                        Text(
                          '${state.currentUser?.communityArea ?? 'Local Community'} · ${stats.overdueVaccinations} overdue vaccine alert${stats.overdueVaccinations == 1 ? '' : 's'}',
                          style: TextStyle(
                            color: PawviaColors.cream.withValues(alpha: 0.9),
                            fontSize: 13,
                          ),
                        ),
                      ],
                    ),
                  ),
                  Container(
                    padding: const EdgeInsets.all(14),
                    decoration: BoxDecoration(
                      color: Colors.white.withValues(alpha: 0.16),
                      shape: BoxShape.circle,
                    ),
                    child: const Icon(Icons.pets_rounded, color: PawviaColors.cream, size: 32),
                  ),
                ],
              ),
            ),
            if (state.errorMessage != null) ...[
              const SizedBox(height: 12),
              Container(
                padding: const EdgeInsets.all(12),
                decoration: BoxDecoration(
                  color: PawviaColors.danger.withValues(alpha: 0.1),
                  borderRadius: BorderRadius.circular(14),
                ),
                child: Row(
                  children: [
                    const Icon(Icons.cloud_off_rounded, color: PawviaColors.danger, size: 20),
                    const SizedBox(width: 8),
                    Expanded(
                      child: Text(
                        state.errorMessage!,
                        style: const TextStyle(fontSize: 12.5, color: PawviaColors.danger),
                      ),
                    ),
                  ],
                ),
              ),
            ],
            const SizedBox(height: 18),

            // Animated Statistics Grid
            GridView.count(
              crossAxisCount: 2,
              crossAxisSpacing: 12,
              mainAxisSpacing: 12,
              childAspectRatio: 1.55,
              shrinkWrap: true,
              physics: const NeverScrollableScrollPhysics(),
              children: [
                _AnimatedStatCard(
                  label: 'Registered Pets',
                  count: stats.totalPets,
                  icon: Icons.pets_rounded,
                  color: PawviaColors.forestGreen,
                ),
                _AnimatedStatCard(
                  label: 'Dogs',
                  count: stats.dogsCount,
                  icon: Icons.cruelty_free_rounded,
                  color: PawviaColors.softOrange,
                ),
                _AnimatedStatCard(
                  label: 'Cats',
                  count: stats.catsCount,
                  icon: Icons.catching_pokemon_rounded,
                  color: const Color(0xFF4A7C59),
                ),
                _AnimatedStatCard(
                  label: 'Vaccinated',
                  count: stats.vaccinatedCount,
                  icon: Icons.verified_user_rounded,
                  color: PawviaColors.success,
                ),
              ],
            ),
            const SizedBox(height: 22),

            // Quick Actions
            Text(
              'Quick Actions',
              style: Theme.of(context).textTheme.titleMedium?.copyWith(fontWeight: FontWeight.w800),
            ),
            const SizedBox(height: 10),
            Wrap(
              spacing: 10,
              runSpacing: 10,
              children: [
                _QuickActionChip(
                  icon: Icons.add_circle_outline_rounded,
                  label: 'Register Pet',
                  onTap: () {
                    if (!state.isAuthenticated) {
                      showPawviaSnack(context, 'Please sign in to register a pet.', isError: true);
                      return;
                    }
                    Navigator.of(context).push(
                      MaterialPageRoute(builder: (_) => const PetFormScreen()),
                    );
                  },
                ),
                _QuickActionChip(
                  icon: Icons.vaccines_rounded,
                  label: 'Vaccinations',
                  onTap: () => Navigator.of(context).push(
                    MaterialPageRoute(builder: (_) => const VaccinationScreen()),
                  ),
                ),
                _QuickActionChip(
                  icon: Icons.favorite_outline_rounded,
                  label: 'Adoptions',
                  onTap: () => Navigator.of(context).push(
                    MaterialPageRoute(builder: (_) => const AdoptionScreen()),
                  ),
                ),
                _QuickActionChip(
                  icon: Icons.campaign_outlined,
                  label: 'Lost Alert',
                  onTap: () => onNavigateTab(2),
                ),
              ],
            ),

            if (lostAlerts.isNotEmpty) ...[
              const SizedBox(height: 22),
              Row(
                mainAxisAlignment: MainAxisAlignment.spaceBetween,
                children: [
                  Text(
                    'Lost Pet Alerts',
                    style: Theme.of(context).textTheme.titleMedium?.copyWith(fontWeight: FontWeight.w800),
                  ),
                  TextButton(onPressed: () => onNavigateTab(2), child: const Text('See all')),
                ],
              ),
              ...lostAlerts.map(
                (r) => Card(
                  margin: const EdgeInsets.only(bottom: 10),
                  child: ListTile(
                    leading: PetNetworkAvatar(url: r.photoUrl, category: r.category, size: 48, radius: 12),
                    title: Text('${r.petName} · ${r.breed}', style: const TextStyle(fontWeight: FontWeight.w700)),
                    subtitle: Text('Last seen: ${r.lastSeenArea} · ${r.dateReported}'),
                    trailing: StatusBadge(label: r.status.toUpperCase(), color: PawviaColors.danger),
                    onTap: () => onNavigateTab(2),
                  ),
                ),
              ),
            ],

            const SizedBox(height: 20),
            Row(
              mainAxisAlignment: MainAxisAlignment.spaceBetween,
              children: [
                Text(
                  'Recent Community Pets',
                  style: Theme.of(context).textTheme.titleMedium?.copyWith(fontWeight: FontWeight.w800),
                ),
                TextButton(onPressed: () => onNavigateTab(1), child: const Text('Directory')),
              ],
            ),
            SizedBox(
              height: 158,
              child: recentPets.isEmpty
                  ? const Center(child: Text('No pets registered yet.'))
                  : ListView.separated(
                      scrollDirection: Axis.horizontal,
                      itemCount: recentPets.length,
                      separatorBuilder: (_, __) => const SizedBox(width: 12),
                      itemBuilder: (_, i) => _MiniPetCard(pet: recentPets[i]),
                    ),
            ),

            const SizedBox(height: 22),
            Row(
              mainAxisAlignment: MainAxisAlignment.spaceBetween,
              children: [
                Text(
                  'Latest Announcements',
                  style: Theme.of(context).textTheme.titleMedium?.copyWith(fontWeight: FontWeight.w800),
                ),
                TextButton(onPressed: () => onNavigateTab(3), child: const Text('View all')),
              ],
            ),
            ...latestAnnouncements.map(
              (a) => Card(
                margin: const EdgeInsets.only(bottom: 10),
                child: Padding(
                  padding: const EdgeInsets.all(14),
                  child: Column(
                    crossAxisAlignment: CrossAxisAlignment.start,
                    children: [
                      Row(
                        children: [
                          StatusBadge(
                            label: a.category.replaceAll('_', ' ').toUpperCase(),
                            color: PawviaColors.forestGreen,
                          ),
                          const Spacer(),
                          if (a.eventDate.isNotEmpty)
                            Text(
                              a.eventDate,
                              style: const TextStyle(fontSize: 11.5, color: PawviaColors.mutedText),
                            ),
                        ],
                      ),
                      const SizedBox(height: 8),
                      Text(a.title, style: const TextStyle(fontWeight: FontWeight.w700, fontSize: 15)),
                      const SizedBox(height: 4),
                      Text(
                        a.content,
                        maxLines: 2,
                        overflow: TextOverflow.ellipsis,
                        style: const TextStyle(fontSize: 13, color: PawviaColors.mutedText),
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

class _AnimatedStatCard extends StatelessWidget {
  final String label;
  final int count;
  final IconData icon;
  final Color color;

  const _AnimatedStatCard({
    required this.label,
    required this.count,
    required this.icon,
    required this.color,
  });

  @override
  Widget build(BuildContext context) {
    return Card(
      child: Padding(
        padding: const EdgeInsets.all(14),
        child: Column(
          crossAxisAlignment: CrossAxisAlignment.start,
          mainAxisAlignment: MainAxisAlignment.spaceBetween,
          children: [
            Row(
              mainAxisAlignment: MainAxisAlignment.spaceBetween,
              children: [
                Container(
                  padding: const EdgeInsets.all(8),
                  decoration: BoxDecoration(
                    color: color.withValues(alpha: 0.14),
                    borderRadius: BorderRadius.circular(10),
                  ),
                  child: Icon(icon, color: color, size: 18),
                ),
                TweenAnimationBuilder<double>(
                  tween: Tween(begin: 0, end: count.toDouble()),
                  duration: const Duration(milliseconds: 650),
                  builder: (_, val, __) => Text(
                    val.toInt().toString(),
                    style: const TextStyle(fontSize: 24, fontWeight: FontWeight.w800),
                  ),
                ),
              ],
            ),
            Text(
              label,
              style: const TextStyle(
                fontSize: 12.5,
                fontWeight: FontWeight.w600,
                color: PawviaColors.mutedText,
              ),
            ),
          ],
        ),
      ),
    );
  }
}

class _QuickActionChip extends StatelessWidget {
  final IconData icon;
  final String label;
  final VoidCallback onTap;

  const _QuickActionChip({required this.icon, required this.label, required this.onTap});

  @override
  Widget build(BuildContext context) {
    return ActionChip(
      avatar: Icon(icon, size: 18, color: PawviaColors.forestGreen),
      label: Text(label, style: const TextStyle(fontWeight: FontWeight.w600)),
      backgroundColor: PawviaColors.cream,
      side: BorderSide.none,
      shape: RoundedRectangleBorder(borderRadius: BorderRadius.circular(12)),
      onPressed: onTap,
    );
  }
}

class _MiniPetCard extends StatelessWidget {
  final PetModel pet;
  const _MiniPetCard({required this.pet});

  @override
  Widget build(BuildContext context) {
    return InkWell(
      borderRadius: BorderRadius.circular(18),
      onTap: () => Navigator.of(context).push(
        MaterialPageRoute(builder: (_) => PetProfileScreen(petId: pet.id, initialPet: pet)),
      ),
      child: SizedBox(
        width: 132,
        child: Card(
          child: Padding(
            padding: const EdgeInsets.all(10),
            child: Column(
              crossAxisAlignment: CrossAxisAlignment.start,
              children: [
                PetNetworkAvatar(url: pet.primaryPhotoUrl, category: pet.category, size: 80, radius: 12),
                const SizedBox(height: 8),
                Text(
                  pet.name,
                  maxLines: 1,
                  overflow: TextOverflow.ellipsis,
                  style: const TextStyle(fontWeight: FontWeight.w700, fontSize: 14),
                ),
                Text(
                  pet.breed,
                  maxLines: 1,
                  overflow: TextOverflow.ellipsis,
                  style: const TextStyle(fontSize: 11.5, color: PawviaColors.mutedText),
                ),
              ],
            ),
          ),
        ),
      ),
    );
  }
}
