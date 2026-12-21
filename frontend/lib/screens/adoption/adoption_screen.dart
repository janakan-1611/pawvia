import 'package:flutter/material.dart';
import 'package:provider/provider.dart';

import '../../config/app_config.dart';
import '../../models/models.dart';
import '../../providers/app_state.dart';
import '../../theme/app_theme.dart';
import '../../widgets/common_widgets.dart';

class AdoptionScreen extends StatelessWidget {
  const AdoptionScreen({super.key});

  void _openEnquiryDialog(BuildContext context, AdoptionModel item) {
    final state = context.read<AppState>();
    if (!state.isAuthenticated) {
      showPawviaSnack(context, 'Please sign in to submit an adoption enquiry.', isError: true);
      return;
    }
    final msgCtrl = TextEditingController();
    final contactCtrl = TextEditingController(text: 'PAWVIA inbox');

    showDialog(
      context: context,
      builder: (_) => AlertDialog(
        title: Text('Enquire about ${item.petName}'),
        content: Column(
          mainAxisSize: MainAxisSize.min,
          children: [
            TextField(
              controller: msgCtrl,
              maxLines: 3,
              decoration: const InputDecoration(labelText: 'Introduce your home & care plan *'),
            ),
            const SizedBox(height: 10),
            TextField(
              controller: contactCtrl,
              decoration: const InputDecoration(labelText: 'Preferred contact method'),
            ),
          ],
        ),
        actions: [
          TextButton(onPressed: () => Navigator.pop(context), child: const Text('Cancel')),
          ElevatedButton(
            onPressed: () async {
              try {
                await state.enquireAdoption(item.id, msgCtrl.text.trim(), contactCtrl.text.trim());
                if (context.mounted) {
                  Navigator.pop(context);
                  showPawviaSnack(context, 'Adoption enquiry submitted!');
                }
              } catch (e) {
                if (context.mounted) showPawviaSnack(context, e.toString(), isError: true);
              }
            },
            child: const Text('Send Enquiry'),
          ),
        ],
      ),
    );
  }

  void _openAddListing(BuildContext context) {
    final state = context.read<AppState>();
    if (!state.isAuthenticated) {
      showPawviaSnack(context, 'Sign in to post an adoption listing.', isError: true);
      return;
    }
    final nameCtrl = TextEditingController();
    final breedCtrl = TextEditingController();
    final ageCtrl = TextEditingController(text: '6 months');
    final descCtrl = TextEditingController();
    final photoCtrl = TextEditingController();
    String category = 'Dog';
    String area = AppConfig.communityAreas[1];

    showDialog(
      context: context,
      builder: (_) => AlertDialog(
        title: const Text('Post for Adoption'),
        content: SingleChildScrollView(
          child: Column(
            mainAxisSize: MainAxisSize.min,
            children: [
              TextField(controller: nameCtrl, decoration: const InputDecoration(labelText: 'Pet Name *')),
              const SizedBox(height: 10),
              DropdownButtonFormField<String>(
                initialValue: category,
                decoration: const InputDecoration(labelText: 'Category'),
                items: AppConfig.petCategories
                    .where((c) => c != 'All')
                    .map((c) => DropdownMenuItem(value: c, child: Text(c)))
                    .toList(),
                onChanged: (v) => category = v ?? 'Dog',
              ),
              const SizedBox(height: 10),
              TextField(controller: breedCtrl, decoration: const InputDecoration(labelText: 'Breed')),
              const SizedBox(height: 10),
              TextField(controller: ageCtrl, decoration: const InputDecoration(labelText: 'Age (e.g. 6 months)')),
              const SizedBox(height: 10),
              TextField(controller: descCtrl, maxLines: 3, decoration: const InputDecoration(labelText: 'Description *')),
              const SizedBox(height: 10),
              TextField(controller: photoCtrl, decoration: const InputDecoration(labelText: 'Photo URL (optional)')),
            ],
          ),
        ),
        actions: [
          TextButton(onPressed: () => Navigator.pop(context), child: const Text('Cancel')),
          ElevatedButton(
            onPressed: () async {
              try {
                await state.submitAdoption({
                  'pet_name': nameCtrl.text.trim(),
                  'category': category,
                  'breed': breedCtrl.text.trim().isEmpty ? 'Mixed' : breedCtrl.text.trim(),
                  'age_label': ageCtrl.text.trim(),
                  'description': descCtrl.text.trim(),
                  'photo_url': photoCtrl.text.trim(),
                  'community_area': area,
                });
                if (context.mounted) {
                  Navigator.pop(context);
                  showPawviaSnack(context, 'Listing submitted for moderator review!');
                }
              } catch (e) {
                if (context.mounted) showPawviaSnack(context, e.toString(), isError: true);
              }
            },
            child: const Text('Submit'),
          ),
        ],
      ),
    );
  }

  @override
  Widget build(BuildContext context) {
    final state = context.watch<AppState>();
    return Scaffold(
      appBar: AppBar(title: const Text('Pet Adoption')),
      floatingActionButton: FloatingActionButton.extended(
        onPressed: () => _openAddListing(context),
        icon: const Icon(Icons.add),
        label: const Text('List Pet'),
      ),
      body: RefreshIndicator(
        onRefresh: state.fetchAdoptions,
        child: state.adoptions.isEmpty
            ? const EmptyStateCard(
                icon: Icons.favorite_outline,
                title: 'No adoption listings',
                subtitle: 'Verified community adoption listings will appear here.',
              )
            : ListView.separated(
                padding: const EdgeInsets.fromLTRB(16, 12, 16, 90),
                itemCount: state.adoptions.length,
                separatorBuilder: (_, __) => const SizedBox(height: 12),
                itemBuilder: (_, i) {
                  final a = state.adoptions[i];
                  return Card(
                    child: Padding(
                      padding: const EdgeInsets.all(14),
                      child: Column(
                        crossAxisAlignment: CrossAxisAlignment.start,
                        children: [
                          Row(
                            children: [
                              PetNetworkAvatar(url: a.photoUrl, category: a.category, size: 78, radius: 16),
                              const SizedBox(width: 14),
                              Expanded(
                                child: Column(
                                  crossAxisAlignment: CrossAxisAlignment.start,
                                  children: [
                                    Text(a.petName, style: const TextStyle(fontSize: 18, fontWeight: FontWeight.w800)),
                                    Text(
                                      '${a.breed} · ${a.ageLabel} · ${a.gender}',
                                      style: const TextStyle(color: PawviaColors.mutedText, fontSize: 12.5),
                                    ),
                                    const SizedBox(height: 8),
                                    Row(
                                      children: [
                                        StatusBadge(
                                          label: a.status.replaceAll('_', ' ').toUpperCase(),
                                          color: a.status == 'available'
                                              ? PawviaColors.success
                                              : PawviaColors.warning,
                                        ),
                                        const SizedBox(width: 8),
                                        Expanded(
                                          child: Text(
                                            a.communityArea,
                                            overflow: TextOverflow.ellipsis,
                                            style: const TextStyle(fontSize: 12, color: PawviaColors.mutedText),
                                          ),
                                        ),
                                      ],
                                    ),
                                  ],
                                ),
                              ),
                            ],
                          ),
                          const SizedBox(height: 10),
                          Text(a.description, style: const TextStyle(fontSize: 13.5)),
                          const SizedBox(height: 10),
                          Row(
                            mainAxisAlignment: MainAxisAlignment.spaceBetween,
                            children: [
                              Text(
                                '${a.enquiryCount} enquir${a.enquiryCount == 1 ? 'y' : 'ies'}',
                                style: const TextStyle(fontSize: 12, color: PawviaColors.mutedText),
                              ),
                              ElevatedButton(
                                onPressed: a.status == 'adopted' ? null : () => _openEnquiryDialog(context, a),
                                child: const Text('Enquire'),
                              ),
                            ],
                          ),
                        ],
                      ),
                    ),
                  );
                },
              ),
      ),
    );
  }
}
