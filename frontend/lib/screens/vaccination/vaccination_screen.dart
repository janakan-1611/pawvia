import 'package:flutter/material.dart';
import 'package:provider/provider.dart';

import '../../providers/app_state.dart';
import '../../theme/app_theme.dart';
import '../../widgets/common_widgets.dart';

class VaccinationScreen extends StatelessWidget {
  const VaccinationScreen({super.key});

  void _showAddDialog(BuildContext context) {
    final state = context.read<AppState>();
    if (!state.isAuthenticated) {
      showPawviaSnack(context, 'Please sign in to add vaccination records.', isError: true);
      return;
    }
    final myPets = state.pets
        .where((p) => p.ownerId == state.currentUser!.id || state.currentUser!.isModeratorOrAdmin)
        .toList();
    if (myPets.isEmpty) {
      showPawviaSnack(context, 'Register a pet first to add a vaccination record.', isError: true);
      return;
    }

    int petId = myPets.first.id;
    final vaccineCtrl = TextEditingController();
    final dateCtrl = TextEditingController(text: '2026-12-21');
    final dueCtrl = TextEditingController(text: '2027-12-21');
    final vetCtrl = TextEditingController();

    showDialog(
      context: context,
      builder: (_) => AlertDialog(
        title: const Text('Add Vaccination Record'),
        content: SingleChildScrollView(
          child: Column(
            mainAxisSize: MainAxisSize.min,
            children: [
              DropdownButtonFormField<int>(
                initialValue: petId,
                decoration: const InputDecoration(labelText: 'Pet'),
                items: myPets
                    .map((p) => DropdownMenuItem(value: p.id, child: Text(p.name)))
                    .toList(),
                onChanged: (v) => petId = v ?? petId,
              ),
              const SizedBox(height: 10),
              TextField(
                controller: vaccineCtrl,
                decoration: const InputDecoration(labelText: 'Vaccine Name *'),
              ),
              const SizedBox(height: 10),
              TextField(
                controller: dateCtrl,
                decoration: const InputDecoration(labelText: 'Vaccination Date (YYYY-MM-DD)'),
              ),
              const SizedBox(height: 10),
              TextField(
                controller: dueCtrl,
                decoration: const InputDecoration(labelText: 'Next Due Date (YYYY-MM-DD)'),
              ),
              const SizedBox(height: 10),
              TextField(
                controller: vetCtrl,
                decoration: const InputDecoration(labelText: 'Vet Name'),
              ),
            ],
          ),
        ),
        actions: [
          TextButton(onPressed: () => Navigator.pop(context), child: const Text('Cancel')),
          ElevatedButton(
            onPressed: () async {
              try {
                await state.addVaccination({
                  'pet_id': petId,
                  'vaccine_name': vaccineCtrl.text.trim(),
                  'vaccination_date': dateCtrl.text.trim(),
                  'next_due_date': dueCtrl.text.trim(),
                  'status': 'Completed',
                  'vet_name': vetCtrl.text.trim(),
                });
                if (context.mounted) {
                  Navigator.pop(context);
                  showPawviaSnack(context, 'Vaccination saved!');
                }
              } catch (e) {
                if (context.mounted) showPawviaSnack(context, e.toString(), isError: true);
              }
            },
            child: const Text('Save'),
          ),
        ],
      ),
    );
  }

  @override
  Widget build(BuildContext context) {
    final state = context.watch<AppState>();
    return Scaffold(
      appBar: AppBar(title: const Text('Vaccination Tracker')),
      floatingActionButton: FloatingActionButton.extended(
        onPressed: () => _showAddDialog(context),
        icon: const Icon(Icons.add),
        label: const Text('Log Vaccine'),
      ),
      body: RefreshIndicator(
        onRefresh: state.fetchVaccinations,
        child: state.vaccinations.isEmpty
            ? const EmptyStateCard(
                icon: Icons.vaccines_outlined,
                title: 'No vaccination records',
                subtitle: 'Track vaccines and automatic overdue reminders here.',
              )
            : ListView.separated(
                padding: const EdgeInsets.fromLTRB(16, 12, 16, 90),
                itemCount: state.vaccinations.length,
                separatorBuilder: (_, __) => const SizedBox(height: 10),
                itemBuilder: (_, i) {
                  final v = state.vaccinations[i];
                  return Card(
                    child: ListTile(
                      leading: Container(
                        padding: const EdgeInsets.all(10),
                        decoration: BoxDecoration(
                          color: PawviaColors.cream,
                          borderRadius: BorderRadius.circular(12),
                        ),
                        child: const Icon(Icons.vaccines_rounded, color: PawviaColors.forestGreen),
                      ),
                      title: Text(
                        '${v.petName} · ${v.vaccineName}',
                        style: const TextStyle(fontWeight: FontWeight.w700),
                      ),
                      subtitle: Text(
                        'Given: ${v.vaccinationDate} · Due: ${v.nextDueDate.isEmpty ? 'N/A' : v.nextDueDate}\n${v.clinicName}',
                      ),
                      isThreeLine: v.clinicName.isNotEmpty,
                      trailing: StatusBadge.forVaccination(v.status),
                    ),
                  );
                },
              ),
      ),
    );
  }
}
