import 'package:flutter/material.dart';
import 'package:provider/provider.dart';

import '../../config/app_config.dart';
import '../../providers/app_state.dart';
import '../../theme/app_theme.dart';
import '../../widgets/common_widgets.dart';

class LostFoundScreen extends StatefulWidget {
  const LostFoundScreen({super.key});

  @override
  State<LostFoundScreen> createState() => _LostFoundScreenState();
}

class _LostFoundScreenState extends State<LostFoundScreen> {
  String _filterType = 'all';
  final _searchCtrl = TextEditingController();

  void _reload() {
    context.read<AppState>().fetchReports(
          type: _filterType,
          search: _searchCtrl.text.trim(),
        );
  }

  void _openReportDialog() {
    final state = context.read<AppState>();
    if (!state.isAuthenticated) {
      showPawviaSnack(context, 'Please sign in to submit a report.', isError: true);
      return;
    }

    String rtype = 'lost';
    String category = 'Dog';
    String area = 'Green Park';
    bool consent = false;
    final nameCtrl = TextEditingController();
    final breedCtrl = TextEditingController();
    final descCtrl = TextEditingController();
    final photoCtrl = TextEditingController();
    final contactCtrl = TextEditingController();

    final areas = AppConfig.communityAreas.where((a) => a != 'All').toList();
    final cats = AppConfig.petCategories.where((c) => c != 'All').toList();

    showDialog(
      context: context,
      builder: (_) => StatefulBuilder(
        builder: (ctx, setModalState) => AlertDialog(
          title: const Text('Report Lost / Found Pet'),
          content: SingleChildScrollView(
            child: Column(
              mainAxisSize: MainAxisSize.min,
              children: [
                SegmentedButton<String>(
                  segments: const [
                    ButtonSegment(value: 'lost', label: Text('Lost')),
                    ButtonSegment(value: 'found', label: Text('Found')),
                  ],
                  selected: {rtype},
                  onSelectionChanged: (s) => setModalState(() => rtype = s.first),
                ),
                const SizedBox(height: 10),
                TextField(controller: nameCtrl, decoration: const InputDecoration(labelText: 'Pet Name / Label *')),
                const SizedBox(height: 10),
                DropdownButtonFormField<String>(
                  initialValue: category,
                  decoration: const InputDecoration(labelText: 'Category'),
                  items: cats.map((c) => DropdownMenuItem(value: c, child: Text(c))).toList(),
                  onChanged: (v) => setModalState(() => category = v ?? 'Dog'),
                ),
                const SizedBox(height: 10),
                TextField(controller: breedCtrl, decoration: const InputDecoration(labelText: 'Breed')),
                const SizedBox(height: 10),
                DropdownButtonFormField<String>(
                  initialValue: area,
                  decoration: const InputDecoration(labelText: 'Last Seen Area'),
                  items: areas.map((a) => DropdownMenuItem(value: a, child: Text(a))).toList(),
                  onChanged: (v) => setModalState(() => area = v ?? area),
                ),
                const SizedBox(height: 10),
                TextField(
                  controller: descCtrl,
                  maxLines: 3,
                  decoration: const InputDecoration(labelText: 'Description *'),
                ),
                const SizedBox(height: 10),
                TextField(controller: photoCtrl, decoration: const InputDecoration(labelText: 'Photo URL (optional)')),
                SwitchListTile(
                  contentPadding: EdgeInsets.zero,
                  value: consent,
                  onChanged: (v) => setModalState(() => consent = v),
                  title: const Text('Share contact with consent', style: TextStyle(fontSize: 13)),
                ),
                if (consent)
                  TextField(
                    controller: contactCtrl,
                    decoration: const InputDecoration(labelText: 'Public-safe contact note'),
                  ),
              ],
            ),
          ),
          actions: [
            TextButton(onPressed: () => Navigator.pop(ctx), child: const Text('Cancel')),
            ElevatedButton(
              onPressed: () async {
                try {
                  await state.createReport({
                    'report_type': rtype,
                    'pet_name': nameCtrl.text.trim(),
                    'category': category,
                    'breed': breedCtrl.text.trim().isEmpty ? 'Unknown' : breedCtrl.text.trim(),
                    'last_seen_area': area,
                    'description': descCtrl.text.trim(),
                    'photo_url': photoCtrl.text.trim(),
                    'contact_consent': consent,
                    'contact_info': consent ? contactCtrl.text.trim() : '',
                  });
                  if (ctx.mounted) {
                    Navigator.pop(ctx);
                    showPawviaSnack(context, 'Report submitted successfully.');
                  }
                } catch (e) {
                  if (ctx.mounted) showPawviaSnack(context, e.toString(), isError: true);
                }
              },
              child: const Text('Submit'),
            ),
          ],
        ),
      ),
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
      appBar: AppBar(title: const Text('Lost & Found', style: TextStyle(fontWeight: FontWeight.w800))),
      floatingActionButton: FloatingActionButton.extended(
        onPressed: _openReportDialog,
        icon: const Icon(Icons.add_alert_outlined),
        label: const Text('Report Pet'),
      ),
      body: Column(
        children: [
          Padding(
            padding: const EdgeInsets.fromLTRB(16, 4, 16, 8),
            child: TextField(
              controller: _searchCtrl,
              decoration: const InputDecoration(
                hintText: 'Search lost or found reports...',
                prefixIcon: Icon(Icons.search),
              ),
              onChanged: (_) => _reload(),
            ),
          ),
          Padding(
            padding: const EdgeInsets.symmetric(horizontal: 16),
            child: SegmentedButton<String>(
              segments: const [
                ButtonSegment(value: 'all', label: Text('All')),
                ButtonSegment(value: 'lost', label: Text('Lost')),
                ButtonSegment(value: 'found', label: Text('Found')),
              ],
              selected: {_filterType},
              onSelectionChanged: (s) {
                setState(() => _filterType = s.first);
                _reload();
              },
            ),
          ),
          const SizedBox(height: 10),
          Expanded(
            child: RefreshIndicator(
              onRefresh: () async => _reload(),
              child: state.reports.isEmpty
                  ? const EmptyStateCard(
                      icon: Icons.saved_search_rounded,
                      title: 'No reports yet',
                      subtitle: 'Great news! There are no active lost or found pet alerts matching your filter.',
                    )
                  : ListView.separated(
                      padding: const EdgeInsets.fromLTRB(16, 4, 16, 90),
                      itemCount: state.reports.length,
                      separatorBuilder: (_, __) => const SizedBox(height: 12),
                      itemBuilder: (_, i) {
                        final r = state.reports[i];
                        final isOwnerOrMod = state.currentUser != null &&
                            (state.currentUser!.id == r.reporterId ||
                                state.currentUser!.isModeratorOrAdmin);
                        return Card(
                          child: Padding(
                            padding: const EdgeInsets.all(14),
                            child: Column(
                              crossAxisAlignment: CrossAxisAlignment.start,
                              children: [
                                Row(
                                  children: [
                                    PetNetworkAvatar(
                                      url: r.photoUrl,
                                      category: r.category,
                                      size: 64,
                                      radius: 14,
                                    ),
                                    const SizedBox(width: 12),
                                    Expanded(
                                      child: Column(
                                        crossAxisAlignment: CrossAxisAlignment.start,
                                        children: [
                                          Row(
                                            children: [
                                              StatusBadge(
                                                label: r.reportType.toUpperCase(),
                                                color: r.reportType == 'lost'
                                                    ? PawviaColors.danger
                                                    : PawviaColors.forestGreen,
                                              ),
                                              const SizedBox(width: 6),
                                              StatusBadge(
                                                label: r.status.toUpperCase(),
                                                color: r.status == 'reunited'
                                                    ? PawviaColors.success
                                                    : PawviaColors.warning,
                                              ),
                                              if (r.moderatorVerified) ...[
                                                const SizedBox(width: 6),
                                                const Icon(
                                                  Icons.verified_rounded,
                                                  size: 16,
                                                  color: PawviaColors.forestGreen,
                                                ),
                                              ],
                                            ],
                                          ),
                                          const SizedBox(height: 6),
                                          Text(
                                            '${r.petName} · ${r.breed}',
                                            style: const TextStyle(fontSize: 16, fontWeight: FontWeight.w800),
                                          ),
                                          Text(
                                            '${r.lastSeenArea} · ${r.dateReported}',
                                            style: const TextStyle(fontSize: 12, color: PawviaColors.mutedText),
                                          ),
                                        ],
                                      ),
                                    ),
                                  ],
                                ),
                                const SizedBox(height: 10),
                                Text(r.description, style: const TextStyle(fontSize: 13.5)),
                                if (r.contactConsent && r.contactInfo.isNotEmpty) ...[
                                  const SizedBox(height: 6),
                                  Text(
                                    'Contact: ${r.contactInfo}',
                                    style: const TextStyle(
                                      fontSize: 12.5,
                                      color: PawviaColors.forestGreen,
                                      fontWeight: FontWeight.w600,
                                    ),
                                  ),
                                ],
                                if (isOwnerOrMod && r.status != 'reunited') ...[
                                  const SizedBox(height: 10),
                                  Align(
                                    alignment: Alignment.centerRight,
                                    child: TextButton.icon(
                                      onPressed: () async {
                                        await state.updateReport(r.id, {'status': 'reunited'});
                                        if (context.mounted) {
                                          showPawviaSnack(context, 'Marked as reunited! ❤️');
                                        }
                                      },
                                      icon: const Icon(Icons.check_circle_outline),
                                      label: const Text('Mark Reunited'),
                                    ),
                                  ),
                                ],
                              ],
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
