import 'package:flutter/material.dart';
import 'package:provider/provider.dart';

import '../../config/app_config.dart';
import '../../providers/app_state.dart';
import '../../theme/app_theme.dart';
import '../../widgets/common_widgets.dart';
import 'pet_form_screen.dart';
import 'pet_profile_screen.dart';

class PetDirectoryScreen extends StatefulWidget {
  const PetDirectoryScreen({super.key});

  @override
  State<PetDirectoryScreen> createState() => _PetDirectoryScreenState();
}

class _PetDirectoryScreenState extends State<PetDirectoryScreen> {
  final _searchCtrl = TextEditingController();
  String _selectedCategory = 'All';
  String _selectedArea = 'All';

  void _applyFilters() {
    context.read<AppState>().fetchPets(
          search: _searchCtrl.text.trim(),
          category: _selectedCategory,
          area: _selectedArea,
        );
  }

  @override
  void dispose() {
    _searchCtrl.dispose();
    super.dispose();
  }

  @override
  Widget build(BuildContext context) {
    final state = context.watch<AppState>();
    return Scaffold(
      appBar: AppBar(
        title: const Text('Pet Directory', style: TextStyle(fontWeight: FontWeight.w800)),
        actions: [
          PopupMenuButton<String>(
            icon: const Icon(Icons.location_on_outlined),
            tooltip: 'Filter by area',
            onSelected: (area) {
              setState(() => _selectedArea = area);
              _applyFilters();
            },
            itemBuilder: (_) => AppConfig.communityAreas
                .map((a) => PopupMenuItem(value: a, child: Text(a)))
                .toList(),
          ),
        ],
      ),
      floatingActionButton: FloatingActionButton.extended(
        onPressed: () {
          if (!state.isAuthenticated) {
            showPawviaSnack(context, 'Please sign in to register a pet.', isError: true);
            return;
          }
          Navigator.of(context).push(
            MaterialPageRoute(builder: (_) => const PetFormScreen()),
          );
        },
        icon: const Icon(Icons.add),
        label: const Text('Add Pet'),
      ),
      body: Column(
        children: [
          Padding(
            padding: const EdgeInsets.fromLTRB(16, 4, 16, 8),
            child: TextField(
              controller: _searchCtrl,
              decoration: InputDecoration(
                hintText: 'Search by pet name or breed...',
                prefixIcon: const Icon(Icons.search),
                suffixIcon: _searchCtrl.text.isNotEmpty
                    ? IconButton(
                        icon: const Icon(Icons.clear),
                        onPressed: () {
                          _searchCtrl.clear();
                          _applyFilters();
                        },
                      )
                    : null,
              ),
              onChanged: (_) => _applyFilters(),
            ),
          ),
          SizedBox(
            height: 44,
            child: ListView.separated(
              padding: const EdgeInsets.symmetric(horizontal: 16),
              scrollDirection: Axis.horizontal,
              itemCount: AppConfig.petCategories.length,
              separatorBuilder: (_, __) => const SizedBox(width: 8),
              itemBuilder: (_, i) {
                final cat = AppConfig.petCategories[i];
                final selected = cat == _selectedCategory;
                return ChoiceChip(
                  label: Text(cat),
                  selected: selected,
                  selectedColor: PawviaColors.forestGreen,
                  labelStyle: TextStyle(
                    color: selected ? Colors.white : PawviaColors.charcoal,
                    fontWeight: FontWeight.w600,
                  ),
                  onSelected: (_) {
                    setState(() => _selectedCategory = cat);
                    _applyFilters();
                  },
                );
              },
            ),
          ),
          const SizedBox(height: 8),
          Expanded(
            child: RefreshIndicator(
              onRefresh: () async => _applyFilters(),
              child: state.pets.isEmpty
                  ? const EmptyStateCard(
                      icon: Icons.pets_outlined,
                      title: 'No pets found',
                      subtitle: 'Try clearing your search filters or register a new community pet.',
                    )
                  : ListView.separated(
                      padding: const EdgeInsets.fromLTRB(16, 4, 16, 90),
                      itemCount: state.pets.length,
                      separatorBuilder: (_, __) => const SizedBox(height: 12),
                      itemBuilder: (_, i) {
                        final pet = state.pets[i];
                        return Card(
                          child: InkWell(
                            borderRadius: BorderRadius.circular(20),
                            onTap: () => Navigator.of(context).push(
                              MaterialPageRoute(
                                builder: (_) => PetProfileScreen(petId: pet.id, initialPet: pet),
                              ),
                            ),
                            child: Padding(
                              padding: const EdgeInsets.all(12),
                              child: Row(
                                children: [
                                  PetNetworkAvatar(
                                    url: pet.primaryPhotoUrl,
                                    category: pet.category,
                                    size: 74,
                                    radius: 16,
                                  ),
                                  const SizedBox(width: 14),
                                  Expanded(
                                    child: Column(
                                      crossAxisAlignment: CrossAxisAlignment.start,
                                      children: [
                                        Row(
                                          children: [
                                            Expanded(
                                              child: Text(
                                                pet.name,
                                                style: const TextStyle(
                                                  fontSize: 16,
                                                  fontWeight: FontWeight.w800,
                                                ),
                                              ),
                                            ),
                                            IconButton(
                                              visualDensity: VisualDensity.compact,
                                              icon: Icon(
                                                pet.isFavourite
                                                    ? Icons.favorite_rounded
                                                    : Icons.favorite_border_rounded,
                                                color: pet.isFavourite
                                                    ? PawviaColors.softOrange
                                                    : PawviaColors.mutedText,
                                              ),
                                              onPressed: () {
                                                if (!state.isAuthenticated) {
                                                  showPawviaSnack(
                                                    context,
                                                    'Sign in to save favourites.',
                                                    isError: true,
                                                  );
                                                  return;
                                                }
                                                state.toggleFavourite(pet.id);
                                              },
                                            ),
                                          ],
                                        ),
                                        Text(
                                          '${pet.breed} · ${pet.ageLabel} · ${pet.gender}',
                                          style: const TextStyle(
                                            fontSize: 12.5,
                                            color: PawviaColors.mutedText,
                                          ),
                                        ),
                                        const SizedBox(height: 8),
                                        Row(
                                          children: [
                                            StatusBadge.forVaccination(pet.vaccinationStatus),
                                            const SizedBox(width: 8),
                                            Expanded(
                                              child: Text(
                                                pet.communityArea,
                                                overflow: TextOverflow.ellipsis,
                                                style: const TextStyle(
                                                  fontSize: 12,
                                                  color: PawviaColors.mutedText,
                                                ),
                                              ),
                                            ),
                                          ],
                                        ),
                                      ],
                                    ),
                                  ),
                                ],
                              ),
                            ),
                          ),
                        );
                      },
                    ),
            ),
          ),
        ],
      ),
    );
  }
}
