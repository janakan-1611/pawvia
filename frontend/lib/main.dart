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

  @override
  Widget build(BuildContext context) => const Scaffold(
        body: Center(child: Text('Pawvia • Community Pet Directory')),
      );
}
