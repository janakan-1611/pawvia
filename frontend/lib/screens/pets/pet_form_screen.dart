import 'package:flutter/material.dart';
import 'package:provider/provider.dart';

import '../../config/app_config.dart';
import '../../models/models.dart';
import '../../providers/app_state.dart';
import '../../widgets/common_widgets.dart';

class PetFormScreen extends StatefulWidget {
  final PetModel? existingPet;
  const PetFormScreen({super.key, this.existingPet});

  @override
  State<PetFormScreen> createState() => _PetFormScreenState();
}

class _PetFormScreenState extends State<PetFormScreen> {
  final _formKey = GlobalKey<FormState>();
  late final TextEditingController _nameCtrl;
  late final TextEditingController _breedCtrl;
  late final TextEditingController _yearsCtrl;
  late final TextEditingController _monthsCtrl;
  late final TextEditingController _notesCtrl;
  late final TextEditingController _descCtrl;
  late final TextEditingController _photoCtrl;
  late final TextEditingController _contactCtrl;

  String _category = 'Dog';
  String _gender = 'Male';
  String _area = 'Green Park';
  String _vacStatus = 'Vaccinated';
  bool _contactConsent = false;
  bool _saving = false;

  @override
  void initState() {
    super.initState();
    final p = widget.existingPet;
    _nameCtrl = TextEditingController(text: p?.name ?? '');
    _breedCtrl = TextEditingController(text: p?.breed ?? '');
    _yearsCtrl = TextEditingController(text: (p?.ageYears ?? 1).toString());
    _monthsCtrl = TextEditingController(text: (p?.ageMonths ?? 0).toString());
    _notesCtrl = TextEditingController(text: p?.medicalNotes ?? '');
    _descCtrl = TextEditingController(text: p?.description ?? '');
    _photoCtrl = TextEditingController(text: p?.primaryPhotoUrl ?? '');
    _contactCtrl = TextEditingController(text: p?.ownerContactDisplay ?? '');
    if (p != null) {
      _category = p.category;
      _gender = p.gender;
      _area = p.communityArea;
      _vacStatus = p.vaccinationStatus;
      _contactConsent = p.contactConsent;
    }
  }

  Future<void> _save() async {
    if (!_formKey.currentState!.validate()) return;
    setState(() => _saving = true);
    final payload = {
      'name': _nameCtrl.text.trim(),
      'category': _category,
      'breed': _breedCtrl.text.trim().isEmpty ? 'Mixed' : _breedCtrl.text.trim(),
      'age_years': int.tryParse(_yearsCtrl.text.trim()) ?? 0,
      'age_months': int.tryParse(_monthsCtrl.text.trim()) ?? 0,
      'gender': _gender,
      'community_area': _area,
      'vaccination_status': _vacStatus,
      'medical_notes': _notesCtrl.text.trim(),
      'description': _descCtrl.text.trim(),
      'primary_photo_url': _photoCtrl.text.trim(),
      'contact_consent': _contactConsent,
      'owner_contact_display': _contactConsent ? _contactCtrl.text.trim() : '',
    };

    try {
      final state = context.read<AppState>();
      if (widget.existingPet == null) {
        await state.addPet(payload);
      } else {
        await state.updatePet(widget.existingPet!.id, payload);
      }
      if (mounted) {
        showPawviaSnack(
          context,
          widget.existingPet == null ? 'Pet registered successfully!' : 'Pet updated!',
        );
        Navigator.pop(context);
      }
    } catch (e) {
      if (mounted) showPawviaSnack(context, e.toString(), isError: true);
    } finally {
      if (mounted) setState(() => _saving = false);
    }
  }

  @override
  void dispose() {
    _nameCtrl.dispose();
    _breedCtrl.dispose();
    _yearsCtrl.dispose();
    _monthsCtrl.dispose();
    _notesCtrl.dispose();
    _descCtrl.dispose();
    _photoCtrl.dispose();
    _contactCtrl.dispose();
    super.dispose();
  }

  @override
  Widget build(BuildContext context) {
    final cats = AppConfig.petCategories.where((c) => c != 'All').toList();
    final areas = AppConfig.communityAreas.where((a) => a != 'All').toList();
    return Scaffold(
      appBar: AppBar(
        title: Text(widget.existingPet == null ? 'Register Pet' : 'Edit Pet'),
      ),
      body: Form(
        key: _formKey,
        child: ListView(
          padding: const EdgeInsets.all(16),
          children: [
            TextFormField(
              controller: _nameCtrl,
              decoration: const InputDecoration(labelText: 'Pet Name *'),
              validator: (v) => (v == null || v.trim().isEmpty) ? 'Required' : null,
            ),
            const SizedBox(height: 12),
            Row(
              children: [
                Expanded(
                  child: DropdownButtonFormField<String>(
                    initialValue: cats.contains(_category) ? _category : 'Dog',
                    decoration: const InputDecoration(labelText: 'Category'),
                    items: cats.map((c) => DropdownMenuItem(value: c, child: Text(c))).toList(),
                    onChanged: (v) => setState(() => _category = v ?? 'Dog'),
                  ),
                ),
                const SizedBox(width: 12),
                Expanded(
                  child: DropdownButtonFormField<String>(
                    initialValue: _gender,
                    decoration: const InputDecoration(labelText: 'Gender'),
                    items: const ['Male', 'Female', 'Unknown']
                        .map((g) => DropdownMenuItem(value: g, child: Text(g)))
                        .toList(),
                    onChanged: (v) => setState(() => _gender = v ?? 'Unknown'),
                  ),
                ),
              ],
            ),
            const SizedBox(height: 12),
            TextFormField(
              controller: _breedCtrl,
              decoration: const InputDecoration(labelText: 'Breed'),
            ),
            const SizedBox(height: 12),
            Row(
              children: [
                Expanded(
                  child: TextFormField(
                    controller: _yearsCtrl,
                    keyboardType: TextInputType.number,
                    decoration: const InputDecoration(labelText: 'Age (Years)'),
                  ),
                ),
                const SizedBox(width: 12),
                Expanded(
                  child: TextFormField(
                    controller: _monthsCtrl,
                    keyboardType: TextInputType.number,
                    decoration: const InputDecoration(labelText: 'Age (Months)'),
                  ),
                ),
              ],
            ),
            const SizedBox(height: 12),
            DropdownButtonFormField<String>(
              initialValue: areas.contains(_area) ? _area : areas.first,
              decoration: const InputDecoration(labelText: 'Community Area'),
              items: areas.map((a) => DropdownMenuItem(value: a, child: Text(a))).toList(),
              onChanged: (v) => setState(() => _area = v ?? _area),
            ),
            const SizedBox(height: 12),
            DropdownButtonFormField<String>(
              initialValue: _vacStatus,
              decoration: const InputDecoration(labelText: 'Vaccination Status'),
              items: const [
                'Vaccinated',
                'Partially Vaccinated',
                'Due Soon',
                'Overdue',
                'Not Vaccinated',
              ].map((s) => DropdownMenuItem(value: s, child: Text(s))).toList(),
              onChanged: (v) => setState(() => _vacStatus = v ?? _vacStatus),
            ),
            const SizedBox(height: 12),
            TextFormField(
              controller: _photoCtrl,
              decoration: const InputDecoration(labelText: 'Photo URL (optional)'),
            ),
            const SizedBox(height: 12),
            TextFormField(
              controller: _descCtrl,
              maxLines: 2,
              decoration: const InputDecoration(labelText: 'Description'),
            ),
            const SizedBox(height: 12),
            TextFormField(
              controller: _notesCtrl,
              maxLines: 2,
              decoration: const InputDecoration(labelText: 'Medical Notes'),
            ),
            const SizedBox(height: 10),
            SwitchListTile(
              contentPadding: EdgeInsets.zero,
              value: _contactConsent,
              onChanged: (v) => setState(() => _contactConsent = v),
              title: const Text('Share optional contact info with consent'),
            ),
            if (_contactConsent)
              TextFormField(
                controller: _contactCtrl,
                decoration: const InputDecoration(
                  labelText: 'Public-safe Contact Label (avoid full phone/address)',
                ),
              ),
            const SizedBox(height: 20),
            ElevatedButton(
              onPressed: _saving ? null : _save,
              child: Text(_saving ? 'Saving...' : 'Save Pet'),
            ),
          ],
        ),
      ),
    );
  }
}
