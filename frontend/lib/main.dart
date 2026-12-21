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
  Widget build(BuildContext context) => const Scaffold(
        body: Center(child: Text('Pawvia • Community Pet Directory')),
      );
}
