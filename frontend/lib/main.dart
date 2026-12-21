import 'package:flutter/material.dart';
import 'package:provider/provider.dart';

import 'app.dart';
import 'providers/app_state.dart';

void main() async {
  WidgetsFlutterBinding.ensureInitialized();
  final state = AppState();
  await state.initialize();
  runApp(
    ChangeNotifierProvider<AppState>.value(
      value: state,
      child: const PawviaApp(),
    ),
  );
}
