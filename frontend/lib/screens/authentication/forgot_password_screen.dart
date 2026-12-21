import 'package:flutter/material.dart';
import 'package:provider/provider.dart';

import '../../providers/app_state.dart';
import '../../widgets/common_widgets.dart';

class ForgotPasswordScreen extends StatefulWidget {
  const ForgotPasswordScreen({super.key});

  @override
  State<ForgotPasswordScreen> createState() => _ForgotPasswordScreenState();
}

class _ForgotPasswordScreenState extends State<ForgotPasswordScreen> {
  final _emailCtrl = TextEditingController();
  bool _sending = false;

  Future<void> _send() async {
    final email = _emailCtrl.text.trim();
    if (!email.contains('@') || !email.contains('.')) {
      showPawviaSnack(context, 'Enter a valid email address.', isError: true);
      return;
    }
    setState(() => _sending = true);
    try {
      final res = await context.read<AppState>().api.post('/auth/forgot-password', {
        'email': email,
      });
      if (mounted) {
        showPawviaSnack(context, res['message']?.toString() ?? 'Request submitted.');
      }
    } catch (e) {
      if (mounted) showPawviaSnack(context, e.toString(), isError: true);
    } finally {
      if (mounted) setState(() => _sending = false);
    }
  }

  @override
  void dispose() {
    _emailCtrl.dispose();
    super.dispose();
  }

  @override
  Widget build(BuildContext context) {
    return Scaffold(
      appBar: AppBar(title: const Text('Reset Password')),
      body: Padding(
        padding: const EdgeInsets.all(24),
        child: Column(
          crossAxisAlignment: CrossAxisAlignment.stretch,
          children: [
            const Text(
              'Enter your registered email address to request a password reset link. '
              '(SMTP delivery is configured via environment placeholder in local demo mode.)',
            ),
            const SizedBox(height: 20),
            TextField(
              controller: _emailCtrl,
              keyboardType: TextInputType.emailAddress,
              decoration: const InputDecoration(
                labelText: 'Email Address',
                prefixIcon: Icon(Icons.email_outlined),
              ),
            ),
            const SizedBox(height: 20),
            ElevatedButton(
              onPressed: _sending ? null : _send,
              child: Text(_sending ? 'Sending...' : 'Request Reset Link'),
            ),
          ],
        ),
      ),
    );
  }
}
