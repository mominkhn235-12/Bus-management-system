#include <iostream>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>
#include <iomanip>
#include <limits>
using namespace std;

// ─────────────────────────────────────────────
//  Forward Declarations
// ─────────────────────────────────────────────
class Ticket;
class Reservation;
class SeatManager;
class Bus;

// ─────────────────────────────────────────────
//  Helper utilities
// ─────────────────────────────────────────────
void clearScreen() {
#ifdef _WIN32  
    system("cls");
#else
    system("clear");
#endif
}

void pauseScreen() {
    cout << "\n  Press Enter to continue...";
    cin.ignore(numeric_limits<streamsize>::max(), '\n');
    cin.get();
}

void printLine(char c = '-', int n = 60) {
    cout << string(n, c) << "\n";
}

void printHeader(const string& title) {
    printLine('=');
    cout << "  " << title << "\n";
    printLine('=');
}

// ─────────────────────────────────────────────
//  CLASS: Ticket  (Composition leaf)
// ─────────────────────────────────────────────
class Ticket {
private:
    int    ticketID;
    float  fare;
    string ticketInfo;
    string passengerName;
    string busNumber;
    string route;
    int    seatNumber;
    string date;
    string genderLabel; // "Female" or "Male"
    static int ticketCount;

public:
    // Constructor
    Ticket(const string& pName, const string& bNum,
        const string& rt, int seat,
        const string& dt, float baseFare,
        const string& gLabel)
        : ticketID(0), fare(baseFare), passengerName(pName),
        busNumber(bNum), route(rt), seatNumber(seat), date(dt),
        genderLabel(gLabel)
    {
        ticketID = ++ticketCount;
        generate();
    }

    // Default constructor for file loading
    Ticket() : ticketID(0), fare(0), seatNumber(0) {}

    // Generate ticket info string
    void generate() {
        ostringstream oss;
        oss << "TKT-" << setw(4) << setfill('0') << ticketID;
        ticketInfo = oss.str();
    }

    // Getters
    int         getTicketID()   const { return ticketID; }
    float       getFare()       const { return fare; }
    string      getTicketInfo() const { return ticketInfo; }
    string      getDate()       const { return date; }
    int         getSeatNumber() const { return seatNumber; }
    string      getBusNumber()  const { return busNumber; }
    string      getRoute()      const { return route; }
    string      getPassengerName() const { return passengerName; }
    static int  getCount() { return ticketCount; }

    // Setters (for file loading)
    void setTicketID(int id) { ticketID = id; }
    void setFare(float f) { fare = f; }
    void setTicketInfo(const string& t) { ticketInfo = t; }
    void setPassengerName(const string& n) { passengerName = n; }
    void setBusNumber(const string& b) { busNumber = b; }
    void setRoute(const string& r) { route = r; }
    void setSeatNumber(int s) { seatNumber = s; }
    void setDate(const string& d) { date = d; }

    // Display
    void display() const {
        printLine('=');
        cout << "  *** TICKET ***\n";
        printLine();
        cout << "  Ticket ID   : " << ticketInfo << "\n";
        cout << "  Passenger   : " << passengerName << "\n";
        cout << "  Gender      : " << genderLabel << "\n";
        cout << "  Bus Number  : " << busNumber << "\n";
        cout << "  Route       : " << route << "\n";
        cout << "  Seat Number : " << seatNumber << "\n";
        cout << "  Date        : " << date << "\n";
        cout << "  Fare        : PKR " << fixed << setprecision(2) << fare << "\n";
        printLine('=');
    }

    // Operator overloading: compare by ticketID objects directly 
    bool operator==(const Ticket& other) const {
        return ticketID == other.ticketID;
    }

    // Operator overloading: stream output
    friend ostream& operator<<(ostream& os, const Ticket& t) {
        os << t.ticketInfo << " | Seat " << t.seatNumber
            << " | PKR " << fixed << setprecision(2) << t.fare;
        return os;
    }
};

int Ticket::ticketCount = 0;

//  Gender enum  (used by SeatManager + Passenger)
enum class Gender { MALE, FEMALE };

// ─────────────────────────────────────────────
//  CLASS: SeatManager  (Automation Module)
//
//  Gender-segregation policy
//  ─────────────────────────
//  Seats are assigned in pairs (row-of-2).
//  Pair 1 → seats 1,2 | Pair 2 → seats 3,4 | …
//
//  Rules (automated, no manual choice):
//  1. A FEMALE passenger is placed in the next
//     free seat of a pair that is either:
//       a. empty (she takes the first slot), or
//       b. already occupied by another female.
//     The adjacent seat in that pair is then
//     RESERVED for females only (locked for males).
//
//  2. A MALE passenger is placed in the next free
//     seat of a pair that has no female occupant
//     and no female-reserved slot.
//
//  3. If no gender-compatible pair exists, the
//     passenger cannot board (system reports full
//     for their gender).
// ─────────────────────────────────────────────
class SeatManager {
public:
    // Per-seat state
    enum class SeatState {
        FREE,            // nobody seated, no reservation
        FEMALE_OCCUPIED, // a female is sitting here
        MALE_OCCUPIED,   // a male is sitting here
        FEMALE_RESERVED  // held for female (partner seat)
    };

private:
    int totalSeats;
    vector<SeatState>  seatState;

    // Pair index (0-based) for a 1-based seat number
    int pairOf(int seat1Based) const { return (seat1Based - 1) / 2; }

    // First seat (1-based) of a pair
    int pairStart(int pairIdx) const { return pairIdx * 2 + 1; }

    bool inBounds(int seat1Based) const {
        return seat1Based >= 1 && seat1Based <= totalSeats;
    }

public:
    SeatManager() : totalSeats(0) {}

    SeatManager(int capacity) : totalSeats(capacity) {
        seatState.assign(capacity, SeatState::FREE);
    }

    // Deep copy
    SeatManager(const SeatManager& o)
        : totalSeats(o.totalSeats), seatState(o.seatState) {}

    SeatManager& operator=(const SeatManager& o) {
        if (this != &o) { totalSeats = o.totalSeats; seatState = o.seatState; }
        return *this;
    }

    // ── Core: gender-aware auto-assign ──────────────────
    // Returns assigned seat number (1-based), or -1 if none found.
    int assignSeat(Gender gender) {
        int pairs = (totalSeats + 1) / 2;

        if (gender == Gender::FEMALE) {
            // Look for a pair that has a free or female-reserved slot
            for (int p = 0; p < pairs; p++) {
                int s1 = pairStart(p);         // e.g. 1, 3, 5 …
                int s2 = s1 + 1;               // e.g. 2, 4, 6 …

                bool s1ok = inBounds(s1);
                bool s2ok = inBounds(s2);

                // Case A: both seats free → take s1, reserve s2 for female
                if (s1ok && s2ok &&
                    seatState[s1 - 1] == SeatState::FREE &&
                    seatState[s2 - 1] == SeatState::FREE)
                {
                    seatState[s1 - 1] = SeatState::FEMALE_OCCUPIED;
                    seatState[s2 - 1] = SeatState::FEMALE_RESERVED;
                    return s1;
                }

                // Case B: s1 female-occupied, s2 free/reserved → place in s2
                if (s1ok && s2ok &&
                    seatState[s1 - 1] == SeatState::FEMALE_OCCUPIED &&
                    (seatState[s2 - 1] == SeatState::FREE ||
                        seatState[s2 - 1] == SeatState::FEMALE_RESERVED))
                {
                    seatState[s2 - 1] = SeatState::FEMALE_OCCUPIED;
                    return s2;
                }

                // Case C: s2 female-occupied (odd-total bus edge case), s1 free
                if (s1ok && s2ok &&
                    seatState[s2 - 1] == SeatState::FEMALE_OCCUPIED &&
                    seatState[s1 - 1] == SeatState::FREE)
                {
                    seatState[s1 - 1] = SeatState::FEMALE_OCCUPIED;
                    return s1;
                }

                // Case D: last seat in odd-total bus, it's free
                if (s1ok && !s2ok && seatState[s1 - 1] == SeatState::FREE) {
                    seatState[s1 - 1] = SeatState::FEMALE_OCCUPIED;
                    return s1;
                }
            }
            return -1; // no female-compatible seat

        }
        else { // MALE
            // Look for a pair with no female presence at all
            for (int p = 0; p < pairs; p++) {
                int s1 = pairStart(p);
                int s2 = s1 + 1;

                bool s1ok = inBounds(s1);
                bool s2ok = inBounds(s2);

                // Skip pairs that have any female occupancy or reservation
                auto hasFemale = [&](int s) {
                    return inBounds(s) &&
                        (seatState[s - 1] == SeatState::FEMALE_OCCUPIED ||
                            seatState[s - 1] == SeatState::FEMALE_RESERVED);
                    };
                if (hasFemale(s1) || hasFemale(s2)) continue;

                // Take first free slot in this male-safe pair
                if (s1ok && seatState[s1 - 1] == SeatState::FREE) {
                    seatState[s1 - 1] = SeatState::MALE_OCCUPIED;
                    return s1;
                }
                if (s2ok && seatState[s2 - 1] == SeatState::FREE) {
                    seatState[s2 - 1] = SeatState::MALE_OCCUPIED;
                    return s2;
                }
            }
            return -1; // no male-compatible seat
        }
    }

    // Release a seat and lift any partner female-reservation if applicable
    bool releaseSeat(int seatNum) {
        if (!inBounds(seatNum)) return false;
        if (seatState[seatNum - 1] == SeatState::FREE) return false;

        SeatState old = seatState[seatNum - 1];
        seatState[seatNum - 1] = SeatState::FREE;

        // If a female leaves, check partner seat
        if (old == SeatState::FEMALE_OCCUPIED) {
            int p = pairOf(seatNum);
            int s1 = pairStart(p);
            int s2 = s1 + 1;
            int partner = (seatNum == s1) ? s2 : s1;

            if (inBounds(partner)) {
                // If partner is female-reserved and now the female left → free it
                if (seatState[partner - 1] == SeatState::FEMALE_RESERVED)
                    seatState[partner - 1] = SeatState::FREE;
                // If partner is also female-occupied, she now has the pair to herself
                // → re-apply reservation on the just-freed seat
                else if (seatState[partner - 1] == SeatState::FEMALE_OCCUPIED)
                    seatState[seatNum - 1] = SeatState::FEMALE_RESERVED;
            }
        }
        return true;
    }

    // Count truly available seats for a gender
    int availableForGender(Gender gender) const {
        int count = 0;
        int pairs = (totalSeats + 1) / 2;
        for (int p = 0; p < pairs; p++) {
            int s1 = pairStart(p), s2 = s1 + 1;
            if (gender == Gender::FEMALE) {
                if (inBounds(s1) && (seatState[s1 - 1] == SeatState::FREE ||
                    seatState[s1 - 1] == SeatState::FEMALE_RESERVED ||
                    seatState[s1 - 1] == SeatState::FEMALE_OCCUPIED)) {
                    if (seatState[s1 - 1] == SeatState::FREE ||
                        seatState[s1 - 1] == SeatState::FEMALE_RESERVED) count++;
                }
                if (inBounds(s2) && (seatState[s2 - 1] == SeatState::FREE ||
                    seatState[s2 - 1] == SeatState::FEMALE_RESERVED ||
                    seatState[s2 - 1] == SeatState::FEMALE_OCCUPIED)) {
                    if (seatState[s2 - 1] == SeatState::FREE ||
                        seatState[s2 - 1] == SeatState::FEMALE_RESERVED) count++;
                }
            }
            else {
                // Male: only count free seats in pairs with no female presence
                bool pairHasFemale = (inBounds(s1) &&
                    (seatState[s1 - 1] == SeatState::FEMALE_OCCUPIED ||
                        seatState[s1 - 1] == SeatState::FEMALE_RESERVED)) ||
                    (inBounds(s2) &&
                        (seatState[s2 - 1] == SeatState::FEMALE_OCCUPIED ||
                            seatState[s2 - 1] == SeatState::FEMALE_RESERVED));
                if (!pairHasFemale) {
                    if (inBounds(s1) && seatState[s1 - 1] == SeatState::FREE) count++;
                    if (inBounds(s2) && seatState[s2 - 1] == SeatState::FREE) count++;
                }
            }
        }
        return count;
    }

    // Total physically unoccupied seats (booked or reserved don't count as occupied)
    int availableCount() const {
        int count = 0;
        for (auto& s : seatState)
            if (s == SeatState::FREE || s == SeatState::FEMALE_RESERVED) count++;
        return count;
    }

    // Truly booked (occupied) count
    int occupiedCount() const {
        int count = 0;
        for (auto& s : seatState)
            if (s == SeatState::FEMALE_OCCUPIED || s == SeatState::MALE_OCCUPIED) count++;
        return count;
    }

    int getTotalSeats() const { return totalSeats; }

    // Visual seat map
    void listSeats() const {
        cout << "\n  Seat Layout (" << totalSeats << " seats, paired by row):\n\n";
        cout << "  Legend: [F]=Female  [M]=Male  [R]=Reserved(F)  [O]=Free\n\n";
        int pairs = (totalSeats + 1) / 2;
        for (int p = 0; p < pairs; p++) {
            int s1 = pairStart(p), s2 = s1 + 1;
            cout << "  Row " << setw(2) << setfill(' ') << (p + 1) << ":  ";
            auto label = [&](int s) -> string {
                if (!inBounds(s)) return "    ";
                string num = (s < 10 ? "0" : "") + to_string(s);
                switch (seatState[s - 1]) {
                case SeatState::FREE:            return "[" + num + "O]";
                case SeatState::FEMALE_OCCUPIED: return "[" + num + "F]";
                case SeatState::MALE_OCCUPIED:   return "[" + num + "M]";
                case SeatState::FEMALE_RESERVED: return "[" + num + "R]";
                }
                return "    ";
                };
            cout << label(s1) << "  " << label(s2) << "\n";
        }
        cout << "\n";
    }

    void reset() { fill(seatState.begin(), seatState.end(), SeatState::FREE); }

    // Serialise: F=female occupied, M=male occupied, R=female reserved, O=free
    string serialise() const {
        string s;
        for (auto& st : seatState) {
            switch (st) {
            case SeatState::FREE:            s += 'O'; break;
            case SeatState::FEMALE_OCCUPIED: s += 'F'; break;
            case SeatState::MALE_OCCUPIED:   s += 'M'; break;
            case SeatState::FEMALE_RESERVED: s += 'R'; break;
            }
        }
        return s;
    }

    void deserialise(const string& s) {
        for (int i = 0; i < totalSeats && i < (int)s.size(); i++) {
            switch (s[i]) {
            case 'F': seatState[i] = SeatState::FEMALE_OCCUPIED; break;
            case 'M': seatState[i] = SeatState::MALE_OCCUPIED;   break;
            case 'R': seatState[i] = SeatState::FEMALE_RESERVED; break;
            default:  seatState[i] = SeatState::FREE;
            }
        }
    }
};

// ─────────────────────────────────────────────
//  CLASS: Reservation  (Composition: owns Ticket)
// ─────────────────────────────────────────────
class Reservation {
private:
    int     reservationID;
    string  date;
    int     seatNumber;
    int     passengerID;
    string  busNumber;
    bool    isActive;
    Ticket* ticket; // Composition — owned by this reservation

    static int reservationCount;

public:
    // Constructor
    Reservation(int pID, const string& bNum, const string& dt,
        int seat, const string& pName, const string& rt, float fare,
        Gender gen)
        : reservationID(0), date(dt), seatNumber(seat),
        passengerID(pID), busNumber(bNum), isActive(true)
    {
        reservationID = ++reservationCount;
        string gLabel = (gen == Gender::FEMALE) ? "Female" : "Male";
        ticket = new Ticket(pName, bNum, rt, seat, dt, fare, gLabel);
    }

    // Default constructor for file loading
    Reservation()
        : reservationID(0), seatNumber(0), passengerID(0), isActive(false), ticket(nullptr) {}

    // Deep copy constructor
    Reservation(const Reservation& other)
        : reservationID(other.reservationID), date(other.date),
        seatNumber(other.seatNumber), passengerID(other.passengerID),
        busNumber(other.busNumber), isActive(other.isActive)
    {
        ticket = other.ticket ? new Ticket(*other.ticket) : nullptr;
    }

    // Assignment operator
    Reservation& operator=(const Reservation& other) {
        if (this != &other) {
            delete ticket;
            reservationID = other.reservationID;
            date = other.date;
            seatNumber = other.seatNumber;
            passengerID = other.passengerID;
            busNumber = other.busNumber;
            isActive = other.isActive;
            ticket = other.ticket ? new Ticket(*other.ticket) : nullptr;
        }
        return *this;
    }

    // Destructor — Ticket destroyed with Reservation (Composition)
    ~Reservation() { delete ticket; }

    // Cancel reservation
    void cancel() { isActive = false; }
    void confirm() { isActive = true; }

    // Getters
    int         getReservationID() const { return reservationID; }
    string      getDate()          const { return date; }
    int         getSeatNumber()    const { return seatNumber; }
    int         getPassengerID()   const { return passengerID; }
    string      getBusNumber()     const { return busNumber; }
    bool        getIsActive()      const { return isActive; }
    Ticket* getTicket()        const { return ticket; }
    static int  getCount() { return reservationCount; }

    // Setters for file loading
    void setReservationID(int id) { reservationID = id; }
    void setDate(const string& d) { date = d; }
    void setSeatNumber(int s) { seatNumber = s; }
    void setPassengerID(int p) { passengerID = p; }
    void setBusNumber(const string& b) { busNumber = b; }
    void setIsActive(bool a) { isActive = a; }
    void setTicket(Ticket* t) { delete ticket; ticket = t; }

    // Operator overloading: compare reservations
    bool operator==(const Reservation& other) const {
        return reservationID == other.reservationID;
    }

    // Display reservation summary
    void display() const {
        cout << "  Res #" << setw(3) << setfill('0') << reservationID
            << " | Bus: " << busNumber
            << " | Seat: " << seatNumber
            << " | Date: " << date
            << " | Status: " << (isActive ? "ACTIVE" : "CANCELLED") << "\n";
    }

    // Display full ticket
    void displayTicket() const {
        if (ticket && isActive)
            ticket->display();
        else
            cout << "  No active ticket for this reservation.\n";
    }
};

int Reservation::reservationCount = 0;

// ─────────────────────────────────────────────
//  CLASS: User  (Abstract Base)
// ─────────────────────────────────────────────
class User {
protected:
    int    userID;
    string name;
    string phone;

public:
    User(int id, const string& n, const string& p)
        : userID(id), name(n), phone(p) {}

    User() : userID(0) {}

    virtual ~User() {}

    // Pure virtual — polymorphism
    virtual void display() const = 0;

    // Getters
    int    getUserID() const { return userID; }
    string getName()   const { return name; }
    string getPhone()  const { return phone; }

    // Setters
    void setUserID(int id) { userID = id; }
    void setName(const string& n) { name = n; }
    void setPhone(const string& p) { phone = p; }

    // Operator overloading: compare users
    bool operator==(const User& other) const { return userID == other.userID; }

    friend ostream& operator<<(ostream& os, const User& u) {
        os << "ID:" << u.userID << " | " << u.name << " | " << u.phone;
        return os;
    }
};

// ─────────────────────────────────────────────
//  CLASS: Passenger  (Derived from User)
// ─────────────────────────────────────────────
class Passenger : public User {
private:
    vector<Reservation> bookingList;
    Gender              gender;
    static int passengerCount;

public:
    Passenger(int id, const string& n, const string& p, Gender g)
        : User(id, n, p), gender(g) {
        ++passengerCount;
    }

    Passenger() : gender(Gender::MALE) { ++passengerCount; }

    ~Passenger() { --passengerCount; }

    static int getCount() { return passengerCount; }

    Gender getGender() const { return gender; }
    string getGenderLabel() const { return gender == Gender::FEMALE ? "Female" : "Male"; }

    // Book a ticket — returns reservation ID or -1 on failure
    int bookTicket(const string& busNum, const string& date,
        int seat, const string& route, float fare) {
        bookingList.emplace_back(userID, busNum, date, seat, name, route, fare, gender);
        return bookingList.back().getReservationID();
    }

    // Cancel by reservation ID
    bool cancelTicket(int resID, SeatManager& sm) {
        for (auto& res : bookingList) {
            if (res.getReservationID() == resID && res.getIsActive()) {
                sm.releaseSeat(res.getSeatNumber());
                res.cancel();
                return true;
            }
        }
        return false;
    }

    // Display all bookings
    void displayBookings() const {
        if (bookingList.empty()) {
            cout << "  No bookings found.\n";
            return;
        }
        for (const auto& r : bookingList)
            r.display();
    }

    // Print a specific ticket
    void printTicket(int resID) const {
        for (const auto& r : bookingList) {
            if (r.getReservationID() == resID) {
                r.displayTicket();
                return;
            }
        }
        cout << "  Reservation not found.\n";
    }

    // Find active reservation for a bus
    Reservation* findActiveReservation(const string& busNum) {
        for (auto& r : bookingList)
            if (r.getBusNumber() == busNum && r.getIsActive())
                return &r;
        return nullptr;
    }

    // Polymorphic display override
    void display() const override {
        cout << "  [Passenger] ID: " << userID
            << " | Name: " << name
            << " | Gender: " << getGenderLabel()
            << " | Phone: " << phone
            << " | Bookings: " << bookingList.size() << "\n";
    }

    vector<Reservation>& getBookings() { return bookingList; }
    const vector<Reservation>& getBookings() const { return bookingList; }
};

int Passenger::passengerCount = 0;

// ─────────────────────────────────────────────
//  CLASS: Vehicle  (Abstract Base)
// ─────────────────────────────────────────────
class Vehicle {
protected:
    int vehicleID;
    int capacity;

public:
    Vehicle(int id, int cap) : vehicleID(id), capacity(cap) {}
    Vehicle() : vehicleID(0), capacity(0) {}
    virtual ~Vehicle() {}

    virtual void display() const = 0;

    int getVehicleID() const { return vehicleID; }
    int getCapacity()  const { return capacity; }

    void setVehicleID(int id) { vehicleID = id; }
    void setCapacity(int cap) { capacity = cap; }

    bool operator==(const Vehicle& other) const { return vehicleID == other.vehicleID; }
};

// ─────────────────────────────────────────────
//  CLASS: Bus  (Derived from Vehicle)
//          Aggregation with SeatManager
// ─────────────────────────────────────────────
class Bus : public Vehicle {
protected:
    string     busNumber;
    string     route;
    float      baseFare;
    SeatManager seatManager; // Aggregation: SeatManager used by Bus

    static int busCount;

public:
    Bus(int id, const string& bNum, const string& rt,
        int cap, float fare)
        : Vehicle(id, cap), busNumber(bNum), route(rt),
        baseFare(fare), seatManager(cap)
    {
        ++busCount;
    }

    Bus() { ++busCount; }
    virtual ~Bus() { --busCount; }

    static int getCount() { return busCount; }

    // Delegate seat operations to SeatManager
    int  assignSeat(Gender g) { return seatManager.assignSeat(g); }
    bool releaseSeat(int s) { return seatManager.releaseSeat(s); }
    bool isSeatAvailable(int /*s*/) { return seatManager.availableCount() > 0; }
    int  availableSeats() { return capacity - seatManager.occupiedCount(); }
    int  availableForGender(Gender g) { return seatManager.availableForGender(g); }
    void listSeats() { seatManager.listSeats(); }
    SeatManager& getSeatManager() { return seatManager; }

    // Getters
    string getBusNumber() const { return busNumber; }
    string getRoute()     const { return route; }
    float  getBaseFare()  const { return baseFare; }

    // Setters (for file loading)
    void setBusNumber(const string& b) { busNumber = b; }
    void setRoute(const string& r) { route = r; }
    void setBaseFare(float f) { baseFare = f; }

    // Operator overloading
    bool operator==(const Bus& other) const { return busNumber == other.busNumber; }

    friend ostream& operator<<(ostream& os, const Bus& b) {
        os << b.busNumber << " | Route: " << b.route
            << " | Cap: " << b.capacity
            << " | Avail: " << b.seatManager.availableCount()
            << " | Fare: PKR " << fixed << setprecision(0) << b.baseFare;
        return os;
    }

    virtual void display() const override {
        cout << "  Bus#" << busNumber
            << " | Route: " << route
            << " | Capacity: " << capacity
            << " | Occupied: " << seatManager.occupiedCount()
            << " | Fare: PKR " << fixed << setprecision(0) << baseFare << "\n";
    }

    // Serialise seat data for file
    string serialiseSeats() const { return seatManager.serialise(); }
    void   deserialiseSeats(const string& s) { seatManager.deserialise(s); }
};

int Bus::busCount = 0;

// ─────────────────────────────────────────────
//  CLASS: LuxuryBus  (Derived from Bus)
// ─────────────────────────────────────────────
class LuxuryBus : public Bus {
private:
    bool  hasAC;
    float extraFare;

    static int luxuryCount;

public:
    LuxuryBus(int id, const string& bNum, const string& rt,
        int cap, float fare, bool ac, float extra)
        : Bus(id, bNum, rt, cap, fare), hasAC(ac), extraFare(extra)
    {
        ++luxuryCount;
    }

    LuxuryBus() : hasAC(false), extraFare(0) { ++luxuryCount; }
    ~LuxuryBus() { --luxuryCount; }

    static int getCount() { return luxuryCount; }

    bool  isACAvailable()  const { return hasAC; }
    float getExtraFare()   const { return extraFare; }
    float getTotalFare()   const { return baseFare + extraFare; }

    void setHasAC(bool a) { hasAC = a; }
    void setExtraFare(float f) { extraFare = f; }

    // Polymorphic display override
    void display() const override {
        cout << "  [LUXURY] Bus#" << busNumber
            << " | Route: " << route
            << " | Capacity: " << capacity
            << " | Occupied: " << seatManager.occupiedCount()
            << " | Fare: PKR " << fixed << setprecision(0) << (baseFare + extraFare)
            << " | AC: " << (hasAC ? "Yes" : "No") << "\n";
    }

    friend ostream& operator<<(ostream& os, const LuxuryBus& lb) {
        os << "[LUXURY] " << lb.busNumber
            << " | Route: " << lb.route
            << " | Fare: PKR " << fixed << setprecision(0) << (lb.baseFare + lb.extraFare)
            << " | AC: " << (lb.hasAC ? "Yes" : "No");
        return os;
    }
};

int LuxuryBus::luxuryCount = 0;

// ─────────────────────────────────────────────
//  CLASS: FileHandler
// ─────────────────────────────────────────────
class FileHandler {
private:
    string busFile;
    string passengerFile;
    string reservationFile;

public:
    FileHandler(const string& bFile = "buses.dat",
        const string& pFile = "passengers.dat",
        const string& rFile = "reservations.dat")
        : busFile(bFile), passengerFile(pFile), reservationFile(rFile) {}

    // ── Save all buses ──
    void saveBuses(const vector<Bus*>& buses) {
        ofstream f(busFile);
        if (!f) { cerr << "  [Error] Cannot open " << busFile << "\n"; return; }
        for (const Bus* b : buses) {
            const LuxuryBus* lb = dynamic_cast<const LuxuryBus*>(b);
            if (lb) {
                f << "LUXURY|" << lb->getVehicleID() << "|"
                    << lb->getBusNumber() << "|" << lb->getRoute() << "|"
                    << lb->getCapacity() << "|" << lb->getBaseFare() << "|"
                    << lb->isACAvailable() << "|" << lb->getExtraFare() << "|"
                    << lb->serialiseSeats() << "\n";
            }
            else {
                f << "BUS|" << b->getVehicleID() << "|"
                    << b->getBusNumber() << "|" << b->getRoute() << "|"
                    << b->getCapacity() << "|" << b->getBaseFare() << "|"
                    << b->serialiseSeats() << "\n";
            }
        }
        f.close();
    }

    // ── Load all buses ──
    void loadBuses(vector<Bus*>& buses) {
        ifstream f(busFile);
        if (!f) return;
        string line;
        while (getline(f, line)) {
            if (line.empty()) continue;
            istringstream ss(line);
            string type; getline(ss, type, '|');
            if (type == "BUS") {
                int id, cap; string bnum, rt, seats; float fare;
                string tok;
                getline(ss, tok, '|'); id = stoi(tok);
                getline(ss, bnum, '|');
                getline(ss, rt, '|');
                getline(ss, tok, '|'); cap = stoi(tok);
                getline(ss, tok, '|'); fare = stof(tok);
                getline(ss, seats);
                Bus* b = new Bus(id, bnum, rt, cap, fare);
                b->deserialiseSeats(seats);
                buses.push_back(b);
            }
            else if (type == "LUXURY") {
                int id, cap; bool ac; string bnum, rt, seats; float fare, extra;
                string tok;
                getline(ss, tok, '|'); id = stoi(tok);
                getline(ss, bnum, '|');
                getline(ss, rt, '|');
                getline(ss, tok, '|'); cap = stoi(tok);
                getline(ss, tok, '|'); fare = stof(tok);
                getline(ss, tok, '|'); ac = stoi(tok);
                getline(ss, tok, '|'); extra = stof(tok);
                getline(ss, seats);
                LuxuryBus* lb = new LuxuryBus(id, bnum, rt, cap, fare, ac, extra);
                lb->deserialiseSeats(seats);
                buses.push_back(lb);
            }
        }
        f.close();
    }

    // ── Save passengers (without reservations — reservations saved separately) ──
    void savePassengers(const vector<Passenger>& passengers) {
        ofstream f(passengerFile);
        if (!f) { cerr << "  [Error] Cannot open " << passengerFile << "\n"; return; }
        for (const auto& p : passengers)
            f << p.getUserID() << "|" << p.getName() << "|" << p.getPhone()
            << "|" << (p.getGender() == Gender::FEMALE ? "F" : "M") << "\n";
        f.close();
    }

    void loadPassengers(vector<Passenger>& passengers) {
        ifstream f(passengerFile);
        if (!f) return;
        string line;
        while (getline(f, line)) {
            if (line.empty()) continue;
            istringstream ss(line);
            string tok;
            int id; string name, phone, gStr;
            getline(ss, tok, '|'); id = stoi(tok);
            getline(ss, name, '|');
            getline(ss, phone, '|');
            getline(ss, gStr);
            Gender g = (gStr == "F") ? Gender::FEMALE : Gender::MALE;
            passengers.emplace_back(id, name, phone, g);
        }
        f.close();
    }

    // ── Save reservations ──
    void saveReservations(const vector<Passenger>& passengers) {
        ofstream f(reservationFile);
        if (!f) { cerr << "  [Error] Cannot open " << reservationFile << "\n"; return; }
        for (const auto& p : passengers) {
            for (const auto& r : p.getBookings()) {
                Ticket* t = r.getTicket();
                string tInfo = t ? t->getTicketInfo() : "";
                float  fare = t ? t->getFare() : 0;
                f << r.getReservationID() << "|"
                    << r.getPassengerID() << "|"
                    << r.getBusNumber() << "|"
                    << r.getDate() << "|"
                    << r.getSeatNumber() << "|"
                    << r.getIsActive() << "|"
                    << tInfo << "|"
                    << fare << "\n";
            }
        }
        f.close();
    }

    string getBusFile()         const { return busFile; }
    string getPassengerFile()   const { return passengerFile; }
    string getReservationFile() const { return reservationFile; }
};

// ─────────────────────────────────────────────
//  CLASS: SystemManager  (Main Controller)
// ─────────────────────────────────────────────
class SystemManager {
private:
    vector<Passenger> passengers;
    vector<Bus*>      buses;
    FileHandler       fileHandler;

    int nextPassengerID;
    int nextBusID;

    // ── Find bus by number ──
    Bus* findBus(const string& busNum) {
        for (Bus* b : buses)
            if (b->getBusNumber() == busNum)
                return b;
        return nullptr;
    }

    // ── Find passenger by ID ──
    Passenger* findPassenger(int id) {
        for (auto& p : passengers)
            if (p.getUserID() == id)
                return &p;
        return nullptr;
    }

    // ── Input helpers ──
    int    getInt(const string& prompt) {
        int v;
        while (true) {
            cout << "  " << prompt;
            if (cin >> v) { cin.ignore(); return v; }
            cin.clear();
            cin.ignore(numeric_limits<streamsize>::max(), '\n');
            cout << "  Invalid input. Try again.\n";
        }
    }

    float  getFloat(const string& prompt) {
        float v;
        while (true) {
            cout << "  " << prompt;
            if (cin >> v) { cin.ignore(); return v; }
            cin.clear();
            cin.ignore(numeric_limits<streamsize>::max(), '\n');
            cout << "  Invalid input. Try again.\n";
        }
    }

    string getString(const string& prompt) {
        string v;
        cout << "  " << prompt;
        getline(cin, v);
        return v;
    }

public:
    SystemManager() : nextPassengerID(100), nextBusID(1) {
        loadData();
        // Restore ID counters
        if (!passengers.empty())
            nextPassengerID = passengers.back().getUserID() + 1;
        if (!buses.empty())
            nextBusID = buses.back()->getVehicleID() + 1;
    }

    ~SystemManager() {
        saveData();
        for (Bus* b : buses) delete b;
    }

    // ════════════ DATA PERSISTENCE ════════════
    void saveData() {
        fileHandler.saveBuses(buses);
        fileHandler.savePassengers(passengers);
        fileHandler.saveReservations(passengers);
        cout << "  Data saved successfully.\n";
    }

    void loadData() {
        fileHandler.loadBuses(buses);
        fileHandler.loadPassengers(passengers);
    }

    // ════════════ BUS MANAGEMENT ════════════
    void addBus() {
        printHeader("ADD NEW BUS");
        int choice = getInt("Bus type: 1=Regular  2=Luxury > ");

        string bNum = getString("Bus number (e.g. BUS-101): ");
        if (findBus(bNum)) {
            cout << "  Bus number already exists.\n";
            pauseScreen(); return;
        }

        string route = getString("Route (e.g. LHR-ISB): ");
        int    cap = getInt("Capacity (seats): ");
        float  fare = getFloat("Base fare (PKR): ");

        if (choice == 2) {
            int  ac = getInt("Air-conditioned? 1=Yes 0=No: ");
            float extra = getFloat("Extra fare for luxury (PKR): ");
            buses.push_back(new LuxuryBus(nextBusID++, bNum, route, cap, fare, ac, extra));
            cout << "\n  Luxury bus added successfully!\n";
        }
        else {
            buses.push_back(new Bus(nextBusID++, bNum, route, cap, fare));
            cout << "\n  Bus added successfully!\n";
        }
        pauseScreen();
    }

    void listBuses() {
        printHeader("ALL BUSES");
        if (buses.empty()) { cout << "  No buses registered.\n"; pauseScreen(); return; }
        for (Bus* b : buses) b->display();
        cout << "\n  Total buses: " << buses.size() << "\n";
        pauseScreen();
    }

    void viewBusSeats() {
        printHeader("VIEW BUS SEATS");
        string bNum = getString("Enter bus number: ");
        Bus* b = findBus(bNum);
        if (!b) { cout << "  Bus not found.\n"; pauseScreen(); return; }
        b->display();
        b->listSeats();
        pauseScreen();
    }

    void removeBus() {
        printHeader("REMOVE BUS");
        string bNum = getString("Enter bus number to remove: ");
        for (auto it = buses.begin(); it != buses.end(); ++it) {
            if ((*it)->getBusNumber() == bNum) {
                delete* it;
                buses.erase(it);
                cout << "  Bus removed.\n";
                pauseScreen(); return;
            }
        }
        cout << "  Bus not found.\n";
        pauseScreen();
    }

    // ════════════ PASSENGER MANAGEMENT ════════════
    void registerPassenger() {
        printHeader("REGISTER PASSENGER");
        string name = getString("Full name: ");
        string phone = getString("Phone number: ");
        int    gc = getInt("Gender: 1=Male  2=Female > ");
        Gender g = (gc == 2) ? Gender::FEMALE : Gender::MALE;

        passengers.emplace_back(nextPassengerID, name, phone, g);
        cout << "\n  Passenger registered!\n";
        cout << "  ID     : " << nextPassengerID << "\n";
        cout << "  Gender : " << (g == Gender::FEMALE ? "Female" : "Male") << "\n";
        nextPassengerID++;
        pauseScreen();
    }

    void listPassengers() {
        printHeader("ALL PASSENGERS");
        if (passengers.empty()) { cout << "  No passengers registered.\n"; pauseScreen(); return; }
        for (const auto& p : passengers) p.display();
        cout << "\n  Total passengers: " << passengers.size() << "\n";
        pauseScreen();
    }

    // ════════════ BOOKING ════════════
    void bookTicket() {
        printHeader("BOOK TICKET");

        if (passengers.empty()) { cout << "  No passengers registered.\n"; pauseScreen(); return; }
        if (buses.empty()) { cout << "  No buses available.\n";       pauseScreen(); return; }

        int pID = getInt("Your passenger ID: ");
        Passenger* p = findPassenger(pID);
        if (!p) { cout << "  Passenger not found.\n"; pauseScreen(); return; }

        cout << "\n  Buses with seats for " << p->getGenderLabel() << " passengers:\n";
        bool anyAvail = false;
        for (Bus* b : buses) {
            if (b->availableForGender(p->getGender()) > 0) { b->display(); anyAvail = true; }
        }
        if (!anyAvail) {
            cout << "  No buses have seats available for " << p->getGenderLabel() << " passengers.\n";
            pauseScreen(); return;
        }

        string bNum = getString("Bus number to book: ");
        Bus* b = findBus(bNum);
        if (!b) { cout << "  Bus not found.\n"; pauseScreen(); return; }

        if (b->availableSeats() == 0) {
            cout << "  Sorry, no seats available on this bus.\n";
            pauseScreen(); return;
        }

        string date = getString("Travel date (DD/MM/YYYY): ");

        // Gender-aware automated seat assignment
        Gender g = p->getGender();
        int avail = b->availableForGender(g);
        if (avail == 0) {
            cout << "\n  Sorry, no seats available for "
                << p->getGenderLabel() << " passengers on this bus.\n";
            cout << "  (Remaining seats are reserved for the other gender.)\n";
            pauseScreen(); return;
        }

        int seat = b->assignSeat(g);
        if (seat == -1) { cout << "  No compatible seat found.\n"; pauseScreen(); return; }

        // Determine fare (luxury extra included)
        float fare = b->getBaseFare();
        LuxuryBus* lb = dynamic_cast<LuxuryBus*>(b);
        if (lb) fare += lb->getExtraFare();

        int resID = p->bookTicket(bNum, date, seat, b->getRoute(), fare);

        cout << "\n";
        printLine('=');
        cout << "  BOOKING CONFIRMED!\n";
        cout << "  Reservation ID : " << resID << "\n";
        cout << "  Passenger      : " << p->getName() << "\n";
        cout << "  Gender         : " << p->getGenderLabel() << "\n";
        cout << "  Bus            : " << bNum << "\n";
        cout << "  Seat           : " << seat
            << " (" << p->getGenderLabel() << " section)\n";
        cout << "  Date           : " << date << "\n";
        cout << "  Fare           : PKR " << fixed << setprecision(2) << fare << "\n";
        printLine('=');

        // Print ticket
        p->printTicket(resID);
        pauseScreen();
    }

    void cancelTicket() {
        printHeader("CANCEL TICKET");

        int pID = getInt("Passenger ID: ");
        Passenger* p = findPassenger(pID);
        if (!p) { cout << "  Passenger not found.\n"; pauseScreen(); return; }

        cout << "  Active reservations:\n";
        bool any = false;
        for (const auto& r : p->getBookings()) {
            if (r.getIsActive()) { r.display(); any = true; }
        }
        if (!any) { cout << "  No active reservations.\n"; pauseScreen(); return; }

        int resID = getInt("Reservation ID to cancel: ");

        // Find the reservation to get bus number
        string busNum;
        for (const auto& r : p->getBookings()) {
            if (r.getReservationID() == resID) { busNum = r.getBusNumber(); break; }
        }

        Bus* b = findBus(busNum);
        if (!b) { cout << "  Associated bus not found.\n"; pauseScreen(); return; }

        if (p->cancelTicket(resID, b->getSeatManager())) {
            cout << "  Reservation #" << resID << " cancelled successfully.\n";
        }
        else {
            cout << "  Could not cancel (invalid ID or already cancelled).\n";
        }
        pauseScreen();
    }

    void viewPassengerBookings() {
        printHeader("VIEW BOOKINGS");

        int pID = getInt("Passenger ID: ");
        Passenger* p = findPassenger(pID);
        if (!p) { cout << "  Passenger not found.\n"; pauseScreen(); return; }

        p->display();
        cout << "\n  Booking history:\n";
        p->displayBookings();
        pauseScreen();
    }

    void printTicket() {
        printHeader("PRINT TICKET");

        int pID = getInt("Passenger ID: ");
        Passenger* p = findPassenger(pID);
        if (!p) { cout << "  Passenger not found.\n"; pauseScreen(); return; }

        int resID = getInt("Reservation ID: ");
        p->printTicket(resID);
        pauseScreen();
    }

    // ════════════ STATISTICS ════════════
    void showStatistics() {
        printHeader("SYSTEM STATISTICS");
        int females = 0, males = 0;
        for (const auto& p : passengers)
            (p.getGender() == Gender::FEMALE ? females : males)++;

        cout << "  Total Passengers      : " << passengers.size() << "\n";
        cout << "    Female              : " << females << "\n";
        cout << "    Male                : " << males << "\n";
        cout << "  Total Buses           : " << buses.size() << "\n";
        cout << "  Regular Buses         : " << (buses.size() - LuxuryBus::getCount()) << "\n";
        cout << "  Luxury Buses          : " << LuxuryBus::getCount() << "\n";
        cout << "  Total Tickets Issued  : " << Ticket::getCount() << "\n";
        cout << "  Total Reservations    : " << Reservation::getCount() << "\n";

        int totalOccupied = 0, totalCap = 0;
        for (Bus* b : buses) {
            totalCap += b->getCapacity();
            totalOccupied += b->getSeatManager().occupiedCount();
        }
        cout << "  Total Seats           : " << totalCap << "\n";
        cout << "  Seats Occupied        : " << totalOccupied << "\n";
        cout << "  Seats Remaining       : " << (totalCap - totalOccupied) << "\n";
        if (totalCap > 0)
            cout << "  Occupancy Rate        : "
            << fixed << setprecision(1)
            << (100.0f * totalOccupied / totalCap) << "%\n";
        cout << "\n  Gender Segregation    : ACTIVE (pairs enforced)\n";
        pauseScreen();
    }

    // ════════════ MAIN MENU ════════════
    void showMenu() {
        while (true) {
            clearScreen();
            printLine('=');
            cout << "    BUS RESERVATION MANAGEMENT SYSTEM\n";
            printLine('=');
            cout << "\n  --- BUS MANAGEMENT ---\n";
            cout << "  1. Add Bus\n";
            cout << "  2. List All Buses\n";
            cout << "  3. View Bus Seat Map\n";
            cout << "  4. Remove Bus\n";
            cout << "\n  --- PASSENGER MANAGEMENT ---\n";
            cout << "  5. Register Passenger\n";
            cout << "  6. List All Passengers\n";
            cout << "\n  --- RESERVATIONS ---\n";
            cout << "  7. Book Ticket\n";
            cout << "  8. Cancel Ticket\n";
            cout << "  9. View My Bookings\n";
            cout << " 10. Print Ticket\n";
            cout << "\n  --- SYSTEM ---\n";
            cout << " 11. System Statistics\n";
            cout << " 12. Save Data\n";
            cout << "  0. Exit\n\n";
            printLine();

            int choice = getInt("Select option: ");
            clearScreen();

            switch (choice) {
            case 1:  addBus();               break;
            case 2:  listBuses();             break;
            case 3:  viewBusSeats();          break;
            case 4:  removeBus();             break;
            case 5:  registerPassenger();     break;
            case 6:  listPassengers();        break;
            case 7:  bookTicket();            break;
            case 8:  cancelTicket();          break;
            case 9:  viewPassengerBookings(); break;
            case 10: printTicket();           break;
            case 11: showStatistics();        break;
            case 12: saveData(); pauseScreen(); break;
            case 0:
                cout << "  Saving and exiting...\n";
                return;
            default:
                cout << "  Invalid option.\n";
                pauseScreen();
            }
        }
    }
};

// ─────────────────────────────────────────────
//  MAIN
// ─────────────────────────────────────────────
int main() {
    SystemManager system;
    system.showMenu();
    return 0;
}

/*
 * ═══════════════════════════════════════════════════════
 *  HOW TO COMPILE & RUN
 * ───────────────────────────────────────────────────────
 *  Windows (MinGW/MSVC):
 *    g++ -std=c++17 -o BusSystem BusReservationSystem.cpp
 *    BusSystem.exe
 *
 *  Linux / macOS:
 *    g++ -std=c++17 -o BusSystem BusReservationSystem.cpp
 *    ./BusSystem
 *
 *  Data files (auto-created on first save):
 *    buses.dat, passengers.dat, reservations.dat
 * ═══════════════════════════════════════════════════════
 *
 *  OOP CONCEPTS MAP
 * ───────────────────────────────────────────────────────
 *  Encapsulation      All data members private/protected
 *  Inheritance        User→Passenger, Vehicle→Bus→LuxuryBus
 *  Polymorphism       display() virtual in User & Vehicle
 *  Operator Overload  ==, <<  in User, Bus, Ticket, Reservation
 *  Static Members     passengerCount, busCount, luxuryCount,
 *                     ticketCount, reservationCount
 *  Composition        Reservation owns Ticket (dynamic alloc,
 *                     deleted in ~Reservation)
 *  Aggregation        Bus uses SeatManager (both independent)
 *  Dynamic Memory     Deep copy constructors, destructors
 *  File Handling      FileHandler saves/loads buses,
 *                     passengers, reservations via .dat files
 *  Abstract Classes   User and Vehicle have pure virtual display()
 * ═══════════════════════════════════════════════════════
 */