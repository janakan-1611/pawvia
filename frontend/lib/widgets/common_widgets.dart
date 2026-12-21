import 'package:flutter/material.dart';
import '../theme/app_theme.dart';

class PetNetworkAvatar extends StatelessWidget {
  final String url;
  final String category;
  final double size;
  final double radius;

  const PetNetworkAvatar({
    super.key,
    required this.url,
    required this.category,
    this.size = 64,
    this.radius = 16,
  });

  IconData _iconForCategory() {
    switch (category.toLowerCase()) {
      case 'cat':
        return Icons.pets;
      case 'bird':
        return Icons.flutter_dash;
      case 'rabbit':
        return Icons.cruelty_free;
      default:
        return Icons.pets;
    }
  }

  @override
  Widget build(BuildContext context) {
    final fallback = Container(
      width: size,
      height: size,
      decoration: BoxDecoration(
        color: PawviaColors.cream,
        borderRadius: BorderRadius.circular(radius),
      ),
      child: Icon(
        _iconForCategory(),
        color: PawviaColors.forestGreen,
        size: size * 0.45,
      ),
    );

    if (url.isEmpty) return fallback;
    return ClipRRect(
      borderRadius: BorderRadius.circular(radius),
      child: Image.network(
        url,
        width: size,
        height: size,
        fit: BoxFit.cover,
        errorBuilder: (_, __, ___) => fallback,
        loadingBuilder: (_, child, progress) =>
            progress == null ? child : fallback,
      ),
    );
  }
}

class StatusBadge extends StatelessWidget {
  final String label;
  final Color color;

  const StatusBadge({super.key, required this.label, required this.color});

  factory StatusBadge.forVaccination(String status) {
    switch (status) {
      case 'Vaccinated':
      case 'Completed':
        return StatusBadge(label: status, color: PawviaColors.success);
      case 'Due Soon':
      case 'Partially Vaccinated':
      case 'Scheduled':
        return StatusBadge(label: status, color: PawviaColors.warning);
      case 'Overdue':
        return StatusBadge(label: status, color: PawviaColors.danger);
      default:
        return StatusBadge(label: status, color: PawviaColors.mutedText);
    }
  }

  @override
  Widget build(BuildContext context) {
    return Container(
      padding: const EdgeInsets.symmetric(horizontal: 10, vertical: 5),
      decoration: BoxDecoration(
        color: color.withValues(alpha: 0.14),
        borderRadius: BorderRadius.circular(99),
      ),
      child: Text(
        label,
        style: TextStyle(
          color: color,
          fontSize: 11.5,
          fontWeight: FontWeight.w700,
        ),
      ),
    );
  }
}

class EmptyStateCard extends StatelessWidget {
  final IconData icon;
  final String title;
  final String subtitle;
  final Widget? action;

  const EmptyStateCard({
    super.key,
    required this.icon,
    required this.title,
    required this.subtitle,
    this.action,
  });

  @override
  Widget build(BuildContext context) {
    return Center(
      child: Padding(
        padding: const EdgeInsets.all(28),
        child: Column(
          mainAxisSize: MainAxisSize.min,
          children: [
            Container(
              padding: const EdgeInsets.all(22),
              decoration: BoxDecoration(
                color: PawviaColors.cream,
                shape: BoxShape.circle,
              ),
              child: Icon(icon, size: 44, color: PawviaColors.forestGreen),
            ),
            const SizedBox(height: 16),
            Text(
              title,
              style: Theme.of(context)
                  .textTheme
                  .titleMedium
                  ?.copyWith(fontWeight: FontWeight.w700),
              textAlign: TextAlign.center,
            ),
            const SizedBox(height: 6),
            Text(
              subtitle,
              style: Theme.of(context)
                  .textTheme
                  .bodyMedium
                  ?.copyWith(color: PawviaColors.mutedText),
              textAlign: TextAlign.center,
            ),
            if (action != null) ...[
              const SizedBox(height: 18),
              action!,
            ],
          ],
        ),
      ),
    );
  }
}

void showPawviaSnack(BuildContext context, String message, {bool isError = false}) {
  ScaffoldMessenger.of(context).showSnackBar(
    SnackBar(
      content: Text(message),
      backgroundColor: isError ? PawviaColors.danger : PawviaColors.forestGreen,
      behavior: SnackBarBehavior.floating,
      shape: RoundedRectangleBorder(borderRadius: BorderRadius.circular(12)),
    ),
  );
}
