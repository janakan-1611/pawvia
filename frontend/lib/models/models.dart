class UserModel {
  final int id;
  final String username;
  final String email;
  final String role;
  final String communityArea;
  final String phone;
  final String profileImage;
  final bool shareContactConsent;
  final bool notificationsEnabled;
  final bool darkModePref;

  UserModel({
    required this.id,
    required this.username,
    required this.email,
    required this.role,
    required this.communityArea,
    this.phone = '',
    this.profileImage = '',
    this.shareContactConsent = false,
    this.notificationsEnabled = true,
    this.darkModePref = false,
  });

  bool get isAdmin => role == 'admin';
  bool get isModeratorOrAdmin => role == 'admin' || role == 'moderator';

  factory UserModel.fromJson(Map<String, dynamic> j) => UserModel(
        id: j['id'] ?? 0,
        username: j['username'] ?? '',
        email: j['email'] ?? '',
        role: j['role'] ?? 'user',
        communityArea: j['community_area'] ?? 'Green Park',
        phone: j['phone'] ?? '',
        profileImage: j['profile_image'] ?? '',
        shareContactConsent: j['share_contact_consent'] == true,
        notificationsEnabled: j['notifications_enabled'] != false,
        darkModePref: j['dark_mode_pref'] == true,
      );
}

class PetModel {
  final int id;
  final int ownerId;
  final String ownerName;
  final String name;
  final String category;
  final String breed;
  final int ageYears;
  final int ageMonths;
  final String gender;
  final String communityArea;
  final String vaccinationStatus;
  final String medicalNotes;
  final String primaryPhotoUrl;
  final bool contactConsent;
  final String ownerContactDisplay;
  final String description;
  final bool isFavourite;
  final List<VaccinationModel> vaccinations;
  final List<Map<String, dynamic>> medicalRecords;

  PetModel({
    required this.id,
    required this.ownerId,
    required this.ownerName,
    required this.name,
    required this.category,
    required this.breed,
    required this.ageYears,
    required this.ageMonths,
    required this.gender,
    required this.communityArea,
    required this.vaccinationStatus,
    this.medicalNotes = '',
    this.primaryPhotoUrl = '',
    this.contactConsent = false,
    this.ownerContactDisplay = '',
    this.description = '',
    this.isFavourite = false,
    this.vaccinations = const [],
    this.medicalRecords = const [],
  });

  String get ageLabel {
    if (ageYears == 0 && ageMonths == 0) return 'Under 1 mo';
    if (ageYears == 0) return '$ageMonths mo';
    if (ageMonths == 0) return '$ageYears yr${ageYears == 1 ? '' : 's'}';
    return '$ageYears yr $ageMonths mo';
  }

  factory PetModel.fromJson(Map<String, dynamic> j) => PetModel(
        id: j['id'] ?? 0,
        ownerId: j['owner_id'] ?? 0,
        ownerName: j['owner_name'] ?? 'Community Member',
        name: j['name'] ?? '',
        category: j['category'] ?? 'Dog',
        breed: j['breed'] ?? 'Mixed',
        ageYears: j['age_years'] ?? 0,
        ageMonths: j['age_months'] ?? 0,
        gender: j['gender'] ?? 'Unknown',
        communityArea: j['community_area'] ?? '',
        vaccinationStatus: j['vaccination_status'] ?? 'Not Vaccinated',
        medicalNotes: j['medical_notes'] ?? '',
        primaryPhotoUrl: j['primary_photo_url'] ?? '',
        contactConsent: j['contact_consent'] == true,
        ownerContactDisplay: j['owner_contact_display'] ?? '',
        description: j['description'] ?? '',
        isFavourite: j['is_favourite'] == true,
        vaccinations: ((j['vaccinations'] ?? []) as List)
            .map((e) => VaccinationModel.fromJson(e))
            .toList(),
        medicalRecords: ((j['medical_records'] ?? []) as List)
            .map((e) => Map<String, dynamic>.from(e))
            .toList(),
      );
}

class VaccinationModel {
  final int id;
  final int petId;
  final String petName;
  final String vaccineName;
  final String vaccinationDate;
  final String nextDueDate;
  final String status;
  final String vetName;
  final String clinicName;
  final String notes;

  VaccinationModel({
    required this.id,
    required this.petId,
    this.petName = '',
    required this.vaccineName,
    required this.vaccinationDate,
    this.nextDueDate = '',
    required this.status,
    this.vetName = '',
    this.clinicName = '',
    this.notes = '',
  });

  factory VaccinationModel.fromJson(Map<String, dynamic> j) => VaccinationModel(
        id: j['id'] ?? 0,
        petId: j['pet_id'] ?? 0,
        petName: j['pet_name'] ?? '',
        vaccineName: j['vaccine_name'] ?? '',
        vaccinationDate: j['vaccination_date'] ?? '',
        nextDueDate: j['next_due_date'] ?? '',
        status: j['status'] ?? 'Completed',
        vetName: j['vet_name'] ?? '',
        clinicName: j['clinic_name'] ?? '',
        notes: j['notes'] ?? '',
      );
}

class LostFoundReportModel {
  final int id;
  final int reporterId;
  final String reporterName;
  final String reportType;
  final String petName;
  final String category;
  final String breed;
  final String description;
  final String photoUrl;
  final String lastSeenArea;
  final String dateReported;
  final String status;
  final bool moderatorVerified;
  final bool contactConsent;
  final String contactInfo;
  final bool isFlagged;

  LostFoundReportModel({
    required this.id,
    required this.reporterId,
    required this.reporterName,
    required this.reportType,
    required this.petName,
    required this.category,
    required this.breed,
    required this.description,
    required this.photoUrl,
    required this.lastSeenArea,
    required this.dateReported,
    required this.status,
    this.moderatorVerified = false,
    this.contactConsent = false,
    this.contactInfo = '',
    this.isFlagged = false,
  });

  factory LostFoundReportModel.fromJson(Map<String, dynamic> j) =>
      LostFoundReportModel(
        id: j['id'] ?? 0,
        reporterId: j['reporter_id'] ?? 0,
        reporterName: j['reporter_name'] ?? 'Member',
        reportType: j['report_type'] ?? 'lost',
        petName: j['pet_name'] ?? '',
        category: j['category'] ?? 'Dog',
        breed: j['breed'] ?? 'Unknown',
        description: j['description'] ?? '',
        photoUrl: j['photo_url'] ?? '',
        lastSeenArea: j['last_seen_area'] ?? '',
        dateReported: j['date_reported'] ?? '',
        status: j['status'] ?? 'open',
        moderatorVerified: j['moderator_verified'] == true,
        contactConsent: j['contact_consent'] == true,
        contactInfo: j['contact_info'] ?? '',
        isFlagged: j['is_flagged'] == true,
      );
}

class AdoptionModel {
  final int id;
  final int postedBy;
  final String postedByName;
  final String petName;
  final String category;
  final String breed;
  final String ageLabel;
  final String gender;
  final String description;
  final String photoUrl;
  final String communityArea;
  final String status;
  final bool moderatorApproved;
  final int enquiryCount;

  AdoptionModel({
    required this.id,
    required this.postedBy,
    required this.postedByName,
    required this.petName,
    required this.category,
    required this.breed,
    required this.ageLabel,
    required this.gender,
    required this.description,
    required this.photoUrl,
    required this.communityArea,
    required this.status,
    this.moderatorApproved = false,
    this.enquiryCount = 0,
  });

  factory AdoptionModel.fromJson(Map<String, dynamic> j) => AdoptionModel(
        id: j['id'] ?? 0,
        postedBy: j['posted_by'] ?? 0,
        postedByName: j['posted_by_name'] ?? 'Community Member',
        petName: j['pet_name'] ?? '',
        category: j['category'] ?? 'Dog',
        breed: j['breed'] ?? 'Mixed',
        ageLabel: j['age_label'] ?? '1 year',
        gender: j['gender'] ?? 'Unknown',
        description: j['description'] ?? '',
        photoUrl: j['photo_url'] ?? '',
        communityArea: j['community_area'] ?? '',
        status: j['status'] ?? 'available',
        moderatorApproved: j['moderator_approved'] == true,
        enquiryCount: j['enquiry_count'] ?? 0,
      );
}

class AnnouncementModel {
  final int id;
  final String authorName;
  final String title;
  final String content;
  final String category;
  final String communityArea;
  final String eventDate;
  final bool isPinned;

  AnnouncementModel({
    required this.id,
    required this.authorName,
    required this.title,
    required this.content,
    required this.category,
    required this.communityArea,
    this.eventDate = '',
    this.isPinned = false,
  });

  factory AnnouncementModel.fromJson(Map<String, dynamic> j) =>
      AnnouncementModel(
        id: j['id'] ?? 0,
        authorName: j['author_name'] ?? 'Admin',
        title: j['title'] ?? '',
        content: j['content'] ?? '',
        category: j['category'] ?? 'notice',
        communityArea: j['community_area'] ?? 'All Areas',
        eventDate: j['event_date'] ?? '',
        isPinned: j['is_pinned'] == true,
      );
}

class NotificationModel {
  final int id;
  final String title;
  final String message;
  final String type;
  final bool isRead;
  final String createdAt;

  NotificationModel({
    required this.id,
    required this.title,
    required this.message,
    required this.type,
    required this.isRead,
    required this.createdAt,
  });

  factory NotificationModel.fromJson(Map<String, dynamic> j) =>
      NotificationModel(
        id: j['id'] ?? 0,
        title: j['title'] ?? '',
        message: j['message'] ?? '',
        type: j['notification_type'] ?? 'info',
        isRead: j['is_read'] == true,
        createdAt: j['created_at'] ?? '',
      );
}

class DashboardStats {
  final int totalPets;
  final int dogsCount;
  final int catsCount;
  final int vaccinatedCount;
  final int overdueVaccinations;
  final int openLostReports;
  final int availableAdoptions;
  final int announcementsCount;

  const DashboardStats({
    this.totalPets = 0,
    this.dogsCount = 0,
    this.catsCount = 0,
    this.vaccinatedCount = 0,
    this.overdueVaccinations = 0,
    this.openLostReports = 0,
    this.availableAdoptions = 0,
    this.announcementsCount = 0,
  });

  factory DashboardStats.fromJson(Map<String, dynamic> j) => DashboardStats(
        totalPets: j['total_pets'] ?? 0,
        dogsCount: j['dogs_count'] ?? 0,
        catsCount: j['cats_count'] ?? 0,
        vaccinatedCount: j['vaccinated_count'] ?? 0,
        overdueVaccinations: j['overdue_vaccinations'] ?? 0,
        openLostReports: j['open_lost_reports'] ?? 0,
        availableAdoptions: j['available_adoptions'] ?? 0,
        announcementsCount: j['announcements_count'] ?? 0,
      );
}
