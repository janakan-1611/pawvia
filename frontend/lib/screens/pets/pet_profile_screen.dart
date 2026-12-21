import 'package:flutter/material.dart';
import 'package:provider/provider.dart';

import '../../models/models.dart';
import '../../providers/app_state.dart';
import '../../theme/app_theme.dart';
import '../../widgets/common_widgets.dart';
import 'pet_form_screen.dart';

class PetProfileScreen extends StatefulWidget {
  final int petId;
  final PetModel? initialPet;
  const PetProfileScreen({super.key, required this.petId, this.initialPet});

  @override
  State<PetProfileScreen> createState() => _PetProfileScreenState();
}

class _PetProfileScreenState extends State<PetProfileScreen> {
  PetModel? _pet;
  bool _loading = true;

  @override
  void initState() {
    super.initState();
    _pet = widget.initialPet;
    _load();
  }

  Future<void> _load() async {
    try {
      final fetched = await context.read<AppState>().fetchPetDetails(widget.petId);
      if (mounted) setState(() => _pet = fetched);
    } catch (_) {} finally {
      if (mounted) setState(() => _loading = false);
    }
  }

  Future<void> _confirmDelete() async {
    final ok = await showDialog<bool>(
      context: context,
      builder: (_) => AlertDialog(
        title: const Text('Delete Pet Record?'),
        content: Text('Are you sure you want to remove ${_pet?.name ?? 'this pet'} from PAWVIA?'),
        actions: [
          TextButton(onPressed: () => Navigator.pop(context, false), child: const Text('Cancel')),
          ElevatedButton(
            style: ElevatedButton.styleFrom(backgroundColor: PawviaColors.danger),
            onPressed: () => Navigator.pop(context, true),
            child: const Text('Delete'),
          ),
        ],
      ),
    );
    if (ok == true && mounted) {
      try {
        await context.read<AppState>().deletePet(widget.petId);
        if (mounted) {
          showPawviaSnack(context, 'Pet record deleted.');
          Navigator.pop(context);
        }
      } catch (e) {
        if (mounted) showPawviaSnack(context, e.toString(), isError: true);
      }
    }
  }

  @override
  Widget build(BuildContext context) {
    final state = context.watch<AppState>();
    final pet = _pet;
    final canEdit = pet != null &&
        state.currentUser != null &&
        (state.currentUser!.id == pet.ownerId || state.currentUser!.isModeratorOrAdmin);

    if (pet == null) {
      return Scaffold(
        appBar: AppBar(),
        body: Center(
          child: _loading ? const CircularProgressIndicator() : const Text('Pet not found.'),
        ),
      );
    }

    return Scaffold(
      appBar: AppBar(
        title: Text(pet.name, style: const TextStyle(fontWeight: FontWeight.w800)),
        actions: [
          IconButton(
            icon: Icon(
              pet.isFavourite ? Icons.favorite_rounded : Icons.favorite_border_rounded,
              color: pet.isFavourite ? PawviaColors.softOrange : null,
            ),
            onPressed: () async {
              if (!state.isAuthenticated) {
                showPawviaSnack(context, 'Sign in to favourite pets.', isError: true);
                return;
              }
              await state.toggleFavourite(pet.id);
              await _load();
            },
          ),
          if (canEdit)
            IconButton(
              icon: const Icon(Icons.edit_outlined),
              onPressed: () async {
                await Navigator.of(context).push(
                  MaterialPageRoute(builder: (_) => PetFormScreen(existingPet: pet)),
                );
                await _load();
              },
            ),
          if (canEdit)
            IconButton(
              icon: const Icon(Icons.delete_outline, color: PawviaColors.danger),
              onPressed: _confirmDelete,
            ),
        ],
      ),
      body: ListView(
        padding: const EdgeInsets.fromLTRB(16, 8, 16, 28),
        children: [
          Center(
            child: PetNetworkAvatar(
              url: pet.primaryPhotoUrl,
              category: pet.category,
              size: 240,
              radius: 26,
            ),
          ),
          const SizedBox(height: 18),
          Row(
            children: [
              Expanded(
                child: Column(
                  crossAxisAlignment: CrossAxisAlignment.start,
                  children: [
                    Text(pet.name, style: const TextStyle(fontSize: 26, fontWeight: FontWeight.w800)),
                    Text(
                      '${pet.category} · ${pet.breed} · ${pet.ageLabel}',
                      style: const TextStyle(color: PawviaColors.mutedText, fontSize: 14),
                    ),
                  ],
                ),
              ),
              StatusBadge.forVaccination(pet.vaccinationStatus),
            ],
          ),
          const SizedBox(height: 16),
          Card(
            child: Padding(
              padding: const EdgeInsets.all(16),
              child: Column(
                crossAxisAlignment: CrossAxisAlignment.start,
                children: [
                  _InfoRow(Icons.location_on_outlined, 'Community Area', pet.communityArea),
                  _InfoRow(Icons.wc_rounded, 'Gender', pet.gender),
                  _InfoRow(Icons.person_outline, 'Registered By', pet.ownerName),
                  if (pet.contactConsent && pet.ownerContactDisplay.isNotEmpty)
                    _InfoRow(Icons.contact_phone_outlined, 'Contact', pet.ownerContactDisplay)
                  else
                    const _InfoRow(Icons.lock_outline, 'Contact', 'Hidden for privacy'),
                ],
              ),
            ),
          ),
          if (pet.description.isNotEmpty) ...[
            const SizedBox(height: 14),
            Card(
              child: Padding(
                padding: const EdgeInsets.all(16),
                child: Column(
                  crossAxisAlignment: CrossAxisAlignment.start,
                  children: [
                    const Text('About', style: TextStyle(fontWeight: FontWeight.w800, fontSize: 16)),
                    const SizedBox(height: 6),
                    Text(pet.description),
                  ],
                ),
              ),
            ),
          ],
          if (pet.medicalNotes.isNotEmpty) ...[
            const SizedBox(height: 14),
            Card(
              child: Padding(
                padding: const EdgeInsets.all(16),
                child: Column(
                  crossAxisAlignment: CrossAxisAlignment.start,
                  children: [
                    const Text('Medical Notes', style: TextStyle(fontWeight: FontWeight.w800, fontSize: 16)),
                    const SizedBox(height: 6),
                    Text(pet.medicalNotes),
                  ],
                ),
              ),
            ),
          ],
          const SizedBox(height: 18),
          const Text('Vaccination History', style: TextStyle(fontWeight: FontWeight.w800, fontSize: 17)),
          const SizedBox(height: 8),
          if (pet.vaccinations.isEmpty)
            const Card(
              child: Padding(
                padding: EdgeInsets.all(16),
                child: Text('No vaccination records logged yet.'),
              ),
            )
          else
            ...pet.vaccinations.map(
              (v) => Card(
                margin: const EdgeInsets.only(bottom: 10),
                child: ListTile(
                  leading: const Icon(Icons.vaccines_rounded, color: PawviaColors.forestGreen),
                  title: Text(v.vaccineName, style: const TextStyle(fontWeight: FontWeight.w700)),
                  subtitle: Text('Given: ${v.vaccinationDate} · Next due: ${v.nextDueDate.isEmpty ? 'N/A' : v.nextDueDate}'),
                  trailing: StatusBadge.forVaccination(v.status),
                ),
              ),
            ),
          const SizedBox(height: 14),
          OutlinedButton.icon(
            onPressed: () => showPawviaSnack(
              context,
              'Thank you. This pet profile has been queued for community moderator review.',
            ),
            icon: const Icon(Icons.flag_outlined),
            label: const Text('Report Profile'),
          ),
        ],
      ),
    );
  }
}

class _InfoRow extends StatelessWidget {
  final IconData icon;
  final String label;
  final String value;
  const _InfoRow(this.icon, this.label, this.value);

  @override
  Widget build(BuildContext context) {
    return Padding(
      padding: const EdgeInsets.symmetric(vertical: 6),
      child: Row(
        children: [
          Icon(icon, size: 18, color: PawviaColors.forestGreen),
          const SizedBox(width: 10),
          Text('$label: ', style: const TextStyle(fontWeight: FontWeight.w600)),
          Expanded(child: Text(value, style: const TextStyle(color: PawviaColors.mutedText))),
        ],
      ),
    );
  }
}
