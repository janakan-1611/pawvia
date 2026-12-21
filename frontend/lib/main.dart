import 'dart:convert';
import 'package:flutter/material.dart';
import 'package:http/http.dart' as http;

void main() => runApp(const PawviaApp());

class PawviaApp extends StatelessWidget {
  const PawviaApp({super.key});

  @override
  Widget build(BuildContext context) => MaterialApp(
        title: 'Pawvia',
        debugShowCheckedModeBanner: false,
        theme: ThemeData(
          colorSchemeSeed: const Color(0xff287c70),
          useMaterial3: true,
        ),
        home: const DirectoryPage(),
      );
}

class DirectoryPage extends StatefulWidget {
  const DirectoryPage({super.key});

  @override
  State<DirectoryPage> createState() => _DirectoryPageState();
}

class _DirectoryPageState extends State<DirectoryPage> {
  // For Flutter Web/desktop use localhost. Android emulator: http://10.0.2.2:8081
  static const api = 'http://localhost:8081/api/pets';
  List pets = [];
  bool loading = true;
  String error = '';

  @override
  void initState() {
    super.initState();
    loadPets();
  }

  Future<void> loadPets() async {
    setState(() {
      loading = true;
      error = '';
    });
    try {
      final r = await http.get(Uri.parse(api));
      if (r.statusCode != 200) {
        throw Exception('Server returned ${r.statusCode}');
      }
      setState(() {
        pets = jsonDecode(r.body);
        loading = false;
      });
    } catch (e) {
      setState(() {
        loading = false;
        error = 'Cannot connect to Pawvia API. Start the C++ backend first.';
      });
    }
  }

  Future<void> deletePet(int id) async {
    final r = await http.delete(Uri.parse('$api/$id'));
    if (r.statusCode == 200) {
      loadPets();
    } else {
      showMessage('Could not delete this record.');
    }
  }

  void showMessage(String s) =>
      ScaffoldMessenger.of(context).showSnackBar(SnackBar(content: Text(s)));

  Future<void> editPet([Map? pet]) async {
    final name = TextEditingController(text: pet?['name'] ?? '');
    final species = TextEditingController(text: pet?['species'] ?? 'Dog');
    final breed = TextEditingController(text: pet?['breed'] ?? '');
    final owner = TextEditingController(text: pet?['owner'] ?? '');
    final contact = TextEditingController(text: pet?['contact'] ?? '');
    final location = TextEditingController(text: pet?['location'] ?? '');
    String status = pet?['status'] ?? 'Active';
    final formKey = GlobalKey<FormState>();

    await showDialog(
      context: context,
      builder: (ctx) => StatefulBuilder(
        builder: (ctx, setDialog) => AlertDialog(
          title: Text(pet == null ? 'Add community pet' : 'Update pet record'),
          content: SizedBox(
            width: 420,
            child: SingleChildScrollView(
              child: Form(
                key: formKey,
                child: Column(
                  mainAxisSize: MainAxisSize.min,
                  children: [
                    for (final item in [
                      ['Pet name', name],
                      ['Species', species],
                      ['Breed', breed],
                      ['Owner name', owner],
                      ['Contact number', contact],
                      ['Community location', location],
                    ])
                      Padding(
                        padding: const EdgeInsets.only(bottom: 10),
                        child: TextFormField(
                          controller: item[1] as TextEditingController,
                          decoration: InputDecoration(
                            labelText: item[0] as String,
                            border: const OutlineInputBorder(),
                          ),
                          validator: (v) =>
                              v == null || v.trim().isEmpty ? 'Required field' : null,
                        ),
                      ),
                    DropdownButtonFormField<String>(
                      value: status,
                      decoration: const InputDecoration(
                        labelText: 'Directory status',
                      ),
                      items: ['Active', 'Missing', 'Reunited', 'Moved']
                          .map((s) => DropdownMenuItem(value: s, child: Text(s)))
                          .toList(),
                      onChanged: (v) => setDialog(() => status = v ?? 'Active'),
                    ),
                  ],
                ),
              ),
            ),
          ),
          actions: [
            TextButton(
              onPressed: () => Navigator.pop(ctx),
              child: const Text('Cancel'),
            ),
            FilledButton(
              onPressed: () async {
                if (!formKey.currentState!.validate()) return;
                final data = {
                  'name': name.text.trim(),
                  'species': species.text.trim(),
                  'breed': breed.text.trim(),
                  'owner': owner.text.trim(),
                  'contact': contact.text.trim(),
                  'location': location.text.trim(),
                  'status': status,
                };
                final r = pet == null
                    ? await http.post(
                        Uri.parse(api),
                        headers: {'Content-Type': 'application/json'},
                        body: jsonEncode(data),
                      )
                    : await http.put(
                        Uri.parse('$api/${pet['id']}'),
                        headers: {'Content-Type': 'application/json'},
                        body: jsonEncode(data),
                      );
                if (ctx.mounted) Navigator.pop(ctx);
                if (r.statusCode == 200 || r.statusCode == 201) {
                  loadPets();
                } else {
                  showMessage('Save failed. Check backend.');
                }
              },
              child: const Text('Save'),
            ),
          ],
        ),
      ),
    );
  }

  @override
  Widget build(BuildContext context) => Scaffold(
        appBar: AppBar(
          title: const Text('Pawvia • Community Pet Directory'),
          actions: [
            IconButton(
              onPressed: loadPets,
              icon: const Icon(Icons.refresh),
              tooltip: 'Refresh',
            ),
          ],
        ),
        floatingActionButton: FloatingActionButton.extended(
          onPressed: () => editPet(),
          icon: const Icon(Icons.add),
          label: const Text('Add pet'),
        ),
        body: Center(
          child: ConstrainedBox(
            constraints: const BoxConstraints(maxWidth: 1000),
            child: Padding(
              padding: const EdgeInsets.all(20),
              child: Column(
                crossAxisAlignment: CrossAxisAlignment.start,
                children: [
                  const Text(
                    'Community pets',
                    style: TextStyle(fontSize: 28, fontWeight: FontWeight.bold),
                  ),
                  const SizedBox(height: 4),
                  const Text(
                    'A shared directory for keeping pet and owner information up to date.',
                  ),
                  const SizedBox(height: 16),
                  if (!loading && error.isNotEmpty)
                    Card(
                      child: ListTile(
                        leading: const Icon(Icons.wifi_off),
                        title: Text(error),
                        trailing: TextButton(
                          onPressed: loadPets,
                          child: const Text('Retry'),
                        ),
                      ),
                    ),
                  Expanded(
                    child: loading
                        ? const Center(child: CircularProgressIndicator())
                        : pets.isEmpty
                            ? const Center(
                                child: Text(
                                  'No pets listed yet. Select “Add pet” to create the first record.',
                                ),
                              )
                            : ListView.separated(
                                itemCount: pets.length,
                                separatorBuilder: (_, __) => const SizedBox(height: 8),
                                itemBuilder: (ctx, i) {
                                  final p = pets[i];
                                  return Card(
                                    child: ListTile(
                                      leading: CircleAvatar(
                                        child: Icon(
                                          p['species'].toString().toLowerCase() == 'cat'
                                              ? Icons.pets
                                              : Icons.cruelty_free,
                                        ),
                                      ),
                                      title: Text('${p['name']} • ${p['species']}'),
                                      subtitle: Text(
                                        '${p['breed']} | Owner: ${p['owner']}\n${p['location']} • ${p['contact']}\nStatus: ${p['status']}',
                                      ),
                                      isThreeLine: true,
                                      trailing: Wrap(
                                        spacing: 0,
                                        children: [
                                          IconButton(
                                            onPressed: () => editPet(Map.from(p)),
                                            icon: const Icon(Icons.edit),
                                            tooltip: 'Edit',
                                          ),
                                          IconButton(
                                            onPressed: () => deletePet(p['id']),
                                            icon: const Icon(Icons.delete_outline),
                                            tooltip: 'Delete',
                                          ),
                                        ],
                                      ),
                                    ),
                                  );
                                },
                              ),
                  ),
                ],
              ),
            ),
          ),
        ),
      );
}
