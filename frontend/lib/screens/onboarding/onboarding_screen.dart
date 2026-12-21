import 'package:flutter/material.dart';
import 'package:provider/provider.dart';

import '../../providers/app_state.dart';
import '../../theme/app_theme.dart';
import '../authentication/login_screen.dart';

class OnboardingScreen extends StatefulWidget {
  const OnboardingScreen({super.key});

  @override
  State<OnboardingScreen> createState() => _OnboardingScreenState();
}

class _OnboardingScreenState extends State<OnboardingScreen> {
  final PageController _pageController = PageController();
  int _pageIndex = 0;

  final List<_OnboardingSlide> _slides = const [
    _OnboardingSlide(
      icon: Icons.pets_rounded,
      accent: PawviaColors.forestGreen,
      title: 'One Directory for Every Pet',
      description:
          'Register pets in your neighbourhood, track vaccination status, and keep medical notes organized in one trusted place.',
    ),
    _OnboardingSlide(
      icon: Icons.campaign_rounded,
      accent: PawviaColors.softOrange,
      title: 'Faster Lost & Found Alerts',
      description:
          'Report lost or found pets instantly with area details and moderator verification so families reunite sooner.',
    ),
    _OnboardingSlide(
      icon: Icons.favorite_rounded,
      accent: Color(0xFF2D8A57),
      title: 'Adopt & Care Together',
      description:
          'Discover verified local adoptions, vaccination camps, and community awareness notices with privacy-first consent.',
    ),
  ];

  Future<void> _finish() async {
    await context.read<AppState>().completeOnboarding();
    if (!mounted) return;
    Navigator.of(context).pushReplacement(
      MaterialPageRoute(builder: (_) => const LoginScreen()),
    );
  }

  @override
  Widget build(BuildContext context) {
    final isLast = _pageIndex == _slides.length - 1;
    return Scaffold(
      backgroundColor: PawviaColors.warmWhite,
      body: SafeArea(
        child: Padding(
          padding: const EdgeInsets.symmetric(horizontal: 24, vertical: 16),
          child: Column(
            children: [
              Align(
                alignment: Alignment.centerRight,
                child: TextButton(
                  onPressed: _finish,
                  child: const Text('Skip'),
                ),
              ),
              Expanded(
                child: PageView.builder(
                  controller: _pageController,
                  itemCount: _slides.length,
                  onPageChanged: (i) => setState(() => _pageIndex = i),
                  itemBuilder: (_, i) {
                    final s = _slides[i];
                    return Column(
                      mainAxisAlignment: MainAxisAlignment.center,
                      children: [
                        Container(
                          width: 210,
                          height: 210,
                          decoration: BoxDecoration(
                            color: PawviaColors.cream,
                            borderRadius: BorderRadius.circular(56),
                          ),
                          child: Icon(s.icon, size: 96, color: s.accent),
                        ),
                        const SizedBox(height: 36),
                        Text(
                          s.title,
                          textAlign: TextAlign.center,
                          style: Theme.of(context).textTheme.headlineSmall?.copyWith(
                                fontWeight: FontWeight.w800,
                                color: PawviaColors.charcoal,
                              ),
                        ),
                        const SizedBox(height: 14),
                        Text(
                          s.description,
                          textAlign: TextAlign.center,
                          style: Theme.of(context).textTheme.bodyLarge?.copyWith(
                                color: PawviaColors.mutedText,
                                height: 1.5,
                              ),
                        ),
                      ],
                    );
                  },
                ),
              ),
              Row(
                mainAxisAlignment: MainAxisAlignment.center,
                children: List.generate(
                  _slides.length,
                  (i) => AnimatedContainer(
                    duration: const Duration(milliseconds: 240),
                    margin: const EdgeInsets.symmetric(horizontal: 4),
                    width: i == _pageIndex ? 26 : 8,
                    height: 8,
                    decoration: BoxDecoration(
                      color: i == _pageIndex
                          ? PawviaColors.forestGreen
                          : const Color(0xFFD7D0C2),
                      borderRadius: BorderRadius.circular(99),
                    ),
                  ),
                ),
              ),
              const SizedBox(height: 28),
              SizedBox(
                width: double.infinity,
                child: ElevatedButton(
                  onPressed: isLast
                      ? _finish
                      : () => _pageController.nextPage(
                            duration: const Duration(milliseconds: 300),
                            curve: Curves.easeOut,
                          ),
                  child: Text(isLast ? 'Get Started' : 'Continue'),
                ),
              ),
              const SizedBox(height: 10),
            ],
          ),
        ),
      ),
    );
  }
}

class _OnboardingSlide {
  final IconData icon;
  final Color accent;
  final String title;
  final String description;

  const _OnboardingSlide({
    required this.icon,
    required this.accent,
    required this.title,
    required this.description,
  });
}
