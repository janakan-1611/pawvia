import 'package:flutter/material.dart';
import 'package:flutter_test/flutter_test.dart';
import 'package:pawvia/providers/app_state.dart';
import 'package:pawvia/screens/authentication/login_screen.dart';
import 'package:pawvia/theme/app_theme.dart';
import 'package:pawvia/widgets/common_widgets.dart';
import 'package:provider/provider.dart';

void main() {
  testWidgets('LoginScreen renders email, password, and login button', (tester) async {
    final state = AppState();
    await tester.pumpWidget(
      ChangeNotifierProvider<AppState>.value(
        value: state,
        child: MaterialApp(theme: AppTheme.lightTheme(), home: const LoginScreen()),
      ),
    );
    expect(find.text('Welcome back'), findsOneWidget);
    expect(find.text('Login'), findsOneWidget);
    expect(find.text('Register'), findsOneWidget);
  });

  testWidgets('StatusBadge displays vaccination status text', (tester) async {
    await tester.pumpWidget(
      MaterialApp(
        home: Scaffold(body: StatusBadge.forVaccination('Vaccinated')),
      ),
    );
    expect(find.text('Vaccinated'), findsOneWidget);
  });
}
