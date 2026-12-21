-- PAWVIA - Community Pet Directory
-- Demo Seed Data (non-user relational records)
-- NOTE: Demo users with secure PBKDF2-SHA256 password hashes are seeded
-- automatically by the C++ backend on first startup if the users table is empty.
--
-- Default Demo Credentials:
--   Admin:     admin@pawvia.local      / Admin@1234
--   Moderator: moderator@pawvia.local  / Mod@1234
--   Member 1:  lokeshsan@pawvia.local  / Pawvia@123
--   Member 2:  ananya@pawvia.local     / Pawvia@123

PRAGMA foreign_keys = ON;

INSERT OR IGNORE INTO pets (id, owner_id, name, category, breed, age_years, age_months, gender, community_area, vaccination_status, medical_notes, primary_photo_url, contact_consent, owner_contact_display, description) VALUES
(1, 3, 'Bruno', 'Dog', 'Golden Retriever', 3, 2, 'Male', 'Green Park', 'Vaccinated', 'Healthy and active. Annual checkup completed.', 'https://images.unsplash.com/photo-1552053831-71594a27632d?w=800', 1, 'Community message enabled (phone hidden)', 'Friendly golden retriever who loves morning walks around Green Park Lake.'),
(2, 4, 'Milo', 'Cat', 'British Shorthair', 2, 0, 'Male', 'Oakwood Avenue', 'Vaccinated', 'Indoor cat. Spayed/neutered and microchipped.', 'https://images.unsplash.com/photo-1514888286974-6c03e2ca1dba?w=800', 0, '', 'Calm grey tabby who enjoys sunlit window sills.'),
(3, 3, 'Coco', 'Dog', 'Indie / Mixed', 1, 6, 'Female', 'Green Park', 'Due Soon', 'Booster shot scheduled for next week.', 'https://images.unsplash.com/photo-1587300003388-59208cc962cb?w=800', 1, 'Contact via PAWVIA community inbox', 'Adopted rescue puppy, playful and great with children.'),
(4, 4, 'Snowy', 'Rabbit', 'Holland Lop', 1, 0, 'Female', 'Maple Colony', 'Not Vaccinated', 'Dietary check recommended for sensitive tummy.', 'https://images.unsplash.com/photo-1585110396000-c9ffd4e4b308?w=800', 0, '', 'Gentle white lop-eared rabbit.'),
(5, 3, 'Kiwi', 'Bird', 'Budgerigar', 2, 4, 'Male', 'Lakeview Enclave', 'Not Vaccinated', 'Regular wing and beak wellness check passed.', 'https://images.unsplash.com/photo-1522926193341-e9ffd686c60f?w=800', 0, '', 'Bright green budgie who mimics whistles.'),
(6, 4, 'Luna', 'Cat', 'Persian', 4, 1, 'Female', 'Oakwood Avenue', 'Overdue', 'Annual rabies booster is overdue. Reminder sent.', 'https://images.unsplash.com/photo-1495360010541-f48722b34f7d?w=800', 1, 'Email available on request', 'Affectionate fluffy white Persian cat.'),
(7, 3, 'Rocky', 'Dog', 'Beagle', 2, 8, 'Male', 'Riverside Layout', 'Partially Vaccinated', 'Completed core series; leptospirosis booster pending.', 'https://images.unsplash.com/photo-1505628346881-b72b27e84530?w=800', 0, '', 'Curious beagle with an amazing nose for treats.'),
(8, 4, 'Simba', 'Cat', 'Orange Tabby', 1, 9, 'Male', 'Maple Colony', 'Vaccinated', 'Healthy weight and coat condition.', 'https://images.unsplash.com/photo-1573865526739-10659fec78a5?w=800', 1, 'Community message enabled', 'Energetic orange tabby rescued near Maple Park.');

INSERT OR IGNORE INTO pet_photos (id, pet_id, photo_url, caption, is_primary) VALUES
(1, 1, 'https://images.unsplash.com/photo-1552053831-71594a27632d?w=800', 'Bruno at Green Park', 1),
(2, 2, 'https://images.unsplash.com/photo-1514888286974-6c03e2ca1dba?w=800', 'Milo relaxing indoors', 1),
(3, 3, 'https://images.unsplash.com/photo-1587300003388-59208cc962cb?w=800', 'Coco smiling', 1),
(4, 6, 'https://images.unsplash.com/photo-1495360010541-f48722b34f7d?w=800', 'Luna portrait', 1);

INSERT OR IGNORE INTO vaccinations (id, pet_id, vaccine_name, vaccination_date, next_due_date, status, vet_name, clinic_name, notes, created_by) VALUES
(1, 1, 'Rabies Vaccine', '2026-03-10', '2027-03-10', 'Completed', 'Dr. Kavitha Rao', 'GreenPaws Vet Clinic', 'No side effects observed.', 3),
(2, 1, 'DHPP 7-in-1 Booster', '2026-04-02', '2027-04-02', 'Completed', 'Dr. Kavitha Rao', 'GreenPaws Vet Clinic', 'Annual booster up to date.', 3),
(3, 2, 'FVRCP Core', '2026-02-14', '2027-02-14', 'Completed', 'Dr. Arun Menon', 'Oakwood Pet Care', 'Annual core protection.', 4),
(4, 3, 'Rabies Booster', '2025-12-28', '2026-12-28', 'Due Soon', 'Dr. Kavitha Rao', 'GreenPaws Vet Clinic', 'Upcoming booster reminder.', 3),
(5, 6, 'Annual Rabies Shot', '2025-11-10', '2026-11-10', 'Overdue', 'Dr. Arun Menon', 'Oakwood Pet Care', 'Please book appointment soon.', 4),
(6, 7, 'Leptospirosis Booster', '2026-06-05', '2026-12-05', 'Overdue', 'Dr. Priya Nair', 'Riverside Animal Hospital', 'Follow-up required.', 3),
(7, 8, 'Rabies & FVRCP', '2026-05-20', '2027-05-20', 'Completed', 'Dr. Arun Menon', 'Oakwood Pet Care', 'Combined visit.', 4);

INSERT OR IGNORE INTO medical_records (id, pet_id, record_type, diagnosis, treatment, vet_name, visit_date, notes, created_by) VALUES
(1, 1, 'Wellness Check', 'Healthy', 'Routine deworming tablet', 'Dr. Kavitha Rao', '2026-08-15', 'Ideal weight: 29 kg.', 3),
(2, 2, 'Dental Check', 'Mild tartar', 'Dental chews advised', 'Dr. Arun Menon', '2026-09-02', 'Re-check in 6 months.', 4),
(3, 3, 'Skin Care', 'Minor seasonal allergy', 'Medicated oatmeal bath', 'Dr. Kavitha Rao', '2026-10-12', 'Resolved completely after 2 weeks.', 3),
(4, 6, 'Routine Exam', 'Healthy coat', 'Vitamin supplement', 'Dr. Arun Menon', '2026-07-20', 'Recommended rabies booster.', 4);

INSERT OR IGNORE INTO lost_found_reports (id, reporter_id, pet_id, report_type, pet_name, category, breed, description, photo_url, last_seen_area, date_reported, status, moderator_verified, verified_by, contact_consent, contact_info) VALUES
(1, 3, NULL, 'lost', 'Buddy', 'Dog', 'Labrador Mix', 'Medium yellow Labrador wearing a red nylon collar with a brass bell. Very friendly and responds to Buddy.', 'https://images.unsplash.com/photo-1543466835-00a7907e9de1?w=800', 'Green Park Gate 2', '2026-12-18', 'verified', 1, 2, 1, 'Contact via PAWVIA community desk'),
(2, 4, NULL, 'found', 'Tiny Ginger Kitten', 'Cat', 'Domestic Shorthair', 'Found a small ginger kitten near the Oakwood bakery bus stop. Safe and currently being fostered.', 'https://images.unsplash.com/photo-1595433707802-6b2626ef1c91?w=800', 'Oakwood Avenue', '2026-12-19', 'verified', 1, 2, 1, 'Message Oakwood moderator team'),
(3, 3, NULL, 'lost', 'Pepper', 'Dog', 'Pug', 'Black pug with a blue harness. Last seen playing near Maple Colony playground.', 'https://images.unsplash.com/photo-1517849845537-4d257902454a?w=800', 'Maple Colony', '2026-12-10', 'reunited', 1, 2, 0, ''),
(4, 4, NULL, 'found', 'Grey Cockatiel', 'Bird', 'Cockatiel', 'Tame grey cockatiel with yellow crest landed on balcony in Lakeview Enclave.', 'https://images.unsplash.com/photo-1552728089-57bdde30beb3?w=800', 'Lakeview Enclave', '2026-12-20', 'open', 0, NULL, 1, 'Community message enabled');

INSERT OR IGNORE INTO adoptions (id, pet_id, posted_by, pet_name, category, breed, age_label, gender, description, photo_url, community_area, status, moderator_approved, approved_by) VALUES
(1, NULL, 2, 'Daisy', 'Dog', 'Indie Puppy', '5 months', 'Female', 'Vaccinated, dewormed, and loves cuddles. Looking for a warm family home.', 'https://images.unsplash.com/photo-1583511655857-d19b40a7a544?w=800', 'Green Park', 'available', 1, 1),
(2, NULL, 4, 'Oliver', 'Cat', 'Tabby Mix', '8 months', 'Male', 'Playful litter-trained kitten who gets along wonderfully with other cats.', 'https://images.unsplash.com/photo-1518791841217-8f162f1e1131?w=800', 'Oakwood Avenue', 'available', 1, 1),
(3, NULL, 3, 'Mochi', 'Rabbit', 'Lionhead', '1 year', 'Female', 'Soft, calm bunny looking for a quiet indoor enclosure.', 'https://images.unsplash.com/photo-1535241749838-299277b6307f?w=800', 'Maple Colony', 'available', 1, 2),
(4, NULL, 4, 'Max', 'Dog', 'Cocker Spaniel', '2 years', 'Male', 'Gentle companion already house-trained. Pending moderator verification.', 'https://images.unsplash.com/photo-1537151625747-768eb6cf92b2?w=800', 'Riverside Layout', 'pending_approval', 0, NULL);

INSERT OR IGNORE INTO announcements (id, author_id, title, content, category, community_area, event_date, is_pinned) VALUES
(1, 1, 'Free Community Rabies Vaccination Camp', 'Join GreenPaws Vet Clinic and the Residents Association this Sunday at Green Park Community Hall from 9:00 AM to 2:00 PM for free anti-rabies vaccinations and health checks.', 'vaccination_camp', 'Green Park', '2026-12-27', 1),
(2, 2, 'Summer & Winter Hydration Tips for Street Pets', 'Please place a shallow bowl of fresh drinking water outside your gate and check on neighbourhood animals during temperature drops.', 'awareness', 'All Areas', '', 1),
(3, 1, 'PAWVIA Weekend Pet Meet & Adoption Fair', 'Meet adoptable pets, exchange care tips, and connect with local veterinarians at Lakeview Park Lawn.', 'event', 'Lakeview Enclave', '2027-01-03', 0),
(4, 1, 'Privacy & Safety Reminder', 'Never post your full residential door number or personal mobile number publicly. Use PAWVIA consent-based contact options only.', 'admin', 'All Areas', '', 0);

INSERT OR IGNORE INTO favourites (id, user_id, pet_id) VALUES
(1, 3, 2),
(2, 3, 1),
(3, 4, 1);

INSERT OR IGNORE INTO notifications (id, user_id, title, message, notification_type, reference_type, reference_id, is_read) VALUES
(1, 3, 'Welcome to PAWVIA', 'Your community pet directory account is ready. Register your pets to track vaccinations and alerts.', 'welcome', 'system', NULL, 0),
(2, 3, 'Vaccination Due Soon', 'Coco has a Rabies Booster due on 2026-12-28.', 'vaccination', 'pet', 3, 0),
(3, 3, 'Overdue Vaccination Alert', 'Rocky has an overdue Leptospirosis Booster from 2026-12-05.', 'vaccination_overdue', 'pet', 7, 0),
(4, 4, 'Overdue Vaccination Alert', 'Luna has an overdue Annual Rabies Shot from 2026-11-10.', 'vaccination_overdue', 'pet', 6, 0),
(5, 3, 'Lost Pet Alert Nearby', 'Buddy (Labrador Mix) was reported lost near Green Park Gate 2.', 'lost_pet', 'report', 1, 0);
