#include "Appointment.h"

Appointment::Appointment() : appointmentId(0), patientId(0), doctorId(0), status(PENDING) {
	date[0] = '\0'; timeSlot[0] = '\0';
}

Appointment::Appointment(int appId, int patId, int docId,
	const char* d, const char* t, AppointmentStatus s)
	: appointmentId(appId), patientId(patId), doctorId(docId), status(s) {
	int dLen = 0;
	while (d[dLen] && d[dLen] != '\r' && d[dLen] != '\n' && dLen < 10) dLen++;
	copyarray(date, d, dLen);
	int tLen = 0;
	while (t[tLen] && t[tLen] != '\r' && t[tLen] != '\n' && tLen < 5) tLen++;
	copyarray(timeSlot, t, tLen);
}

int Appointment::getAppointmentId() const { return appointmentId; }
int Appointment::getPatientId() const { return patientId; }
int Appointment::getDoctorId() const { return doctorId; }
const char* Appointment::getDate() const { return date; }
const char* Appointment::getTimeSlot() const { return timeSlot; }
AppointmentStatus Appointment::getStatus() const { return status; }
void Appointment::setStatus(AppointmentStatus s) { status = s; }

bool Appointment::operator==(const Appointment& other) const {
	if (status == CANCELLED || other.status == CANCELLED) return false;
	return doctorId == other.doctorId &&
		strEqual(date, other.date) &&
		strEqual(timeSlot, other.timeSlot);
}

std::ostream& operator<<(std::ostream& os, const Appointment& a) {
	os << "ID: " << a.appointmentId
		<< " | PatientID: " << a.patientId
		<< " | DoctorID: " << a.doctorId
		<< " | Date: " << a.date
		<< " | Time: " << a.timeSlot
		<< " | Status: " << Appointment::statusToStr(a.status);
	return os;
}

void Appointment::display() const { std::cout << *this << std::endl; }

const char* Appointment::statusToStr(AppointmentStatus s) {
	switch (s) {
	case PENDING:   return "pending";
	case COMPLETED: return "completed";
	case CANCELLED: return "cancelled";
	case NO_SHOW:   return "no-show";
	default:        return "unknown";
	}
}

AppointmentStatus Appointment::strToStatus(const char* s) {
	if (!s) return PENDING;
	char clean[32] = {};
	int i = 0;
	for (; s[i] && i < 30; i++) {
		if (s[i] == '\r' || s[i] == '\n') break;
		clean[i] = s[i];
	}
	clean[i] = '\0';
	if (strEqual(clean, "pending"))   return PENDING;
	if (strEqual(clean, "completed")) return COMPLETED;
	if (strEqual(clean, "cancelled")) return CANCELLED;
	if (strEqual(clean, "no-show"))   return NO_SHOW;
	return PENDING;
}