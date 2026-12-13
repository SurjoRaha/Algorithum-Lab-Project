/*
 * =====================================================================
 *  HOSPITAL MANAGEMENT SYSTEM  (C++ Version)
 * ---------------------------------------------------------------------
 *  Features
 *    - Patient, Doctor and Appointment management (OOP, STL vector)
 *    - SEARCHING algorithms : Linear Search, Binary Search
 *    - SORTING algorithms   : Bubble, Selection, Insertion, Merge, Quick
 *    - Every algorithm reports: comparisons, swaps/moves and time taken
 *    - Input validation (age, phone, date, duplicate IDs, ...)
 *    - Algorithm comparison (benchmark) mode for viva demonstration
 *
 *  Compile : g++ -std=c++17 -Wall -Wextra -O2 hospital_management.cpp -o hms
 *  Run     : ./hms
 * =====================================================================
 */

#include <algorithm>   // std::swap, std::shuffle-free helpers
#include <chrono>      // timing the algorithms
#include <cctype>      // std::tolower, std::isdigit
#include <cstdlib>     // std::strtol
#include <iomanip>     // std::setw, std::setprecision
#include <iostream>
#include <random>
#include <stdexcept>
#include <string>
#include <vector>

using namespace std;

// =====================================================================
//  PART 1 : COMMON TYPES AND HELPERS
// =====================================================================

// Thrown when the input stream ends (Ctrl+D / Ctrl+Z or piped input finished)
struct EndOfInput : runtime_error
{
    EndOfInput() : runtime_error("End of input") {}
};

// Counts the work done by an algorithm (used to compare algorithms)
struct Stats
{
    long long comparisons = 0;
    long long swaps = 0;     // swaps for Bubble/Selection/Quick, shifts for Insertion,
                             // element writes for Merge Sort
    double microseconds = 0; // running time

    void reset() { comparisons = swaps = 0; microseconds = 0; }
};

// Small stopwatch used around every algorithm call
class Timer
{
    chrono::steady_clock::time_point start_;

public:
    Timer() : start_(chrono::steady_clock::now()) {}
    double elapsedMicroseconds() const
    {
        return chrono::duration<double, micro>(chrono::steady_clock::now() - start_).count();
    }
};

// =====================================================================
//  PART 2 : SORTING ALGORITHMS  (generic - work for any data type)
//  "less(a, b)" must return true when a should come BEFORE b.
// =====================================================================
namespace Sorting
{
    enum class Algo { Bubble = 1, Selection, Insertion, Merge, Quick };

    inline string name(Algo a)
    {
        switch (a)
        {
        case Algo::Bubble:    return "Bubble Sort";
        case Algo::Selection: return "Selection Sort";
        case Algo::Insertion: return "Insertion Sort";
        case Algo::Merge:     return "Merge Sort";
        case Algo::Quick:     return "Quick Sort";
        }
        return "Unknown";
    }

    inline string complexity(Algo a)
    {
        switch (a)
        {
        case Algo::Bubble:    return "Best O(n) | Avg/Worst O(n^2) | Stable";
        case Algo::Selection: return "O(n^2) always | Not stable";
        case Algo::Insertion: return "Best O(n) | Avg/Worst O(n^2) | Stable";
        case Algo::Merge:     return "O(n log n) always | Stable | Extra O(n) memory";
        case Algo::Quick:     return "Avg O(n log n) | Worst O(n^2) | Not stable";
        }
        return "";
    }

    // ---------- 1) Bubble Sort ----------
    // Repeatedly swaps adjacent elements that are in the wrong order.
    template <typename T, typename Less>
    void bubbleSort(vector<T> &a, Less less, Stats &st)
    {
        int n = static_cast<int>(a.size());
        for (int i = 0; i < n - 1; ++i)
        {
            bool swapped = false;
            for (int j = 0; j < n - i - 1; ++j)
            {
                ++st.comparisons;
                if (less(a[j + 1], a[j]))
                {
                    swap(a[j], a[j + 1]);
                    ++st.swaps;
                    swapped = true;
                }
            }
            if (!swapped) break; // already sorted -> stop early (optimisation)
        }
    }

    // ---------- 2) Selection Sort ----------
    // Finds the smallest remaining element and puts it at the front.
    template <typename T, typename Less>
    void selectionSort(vector<T> &a, Less less, Stats &st)
    {
        int n = static_cast<int>(a.size());
        for (int i = 0; i < n - 1; ++i)
        {
            int minIdx = i;
            for (int j = i + 1; j < n; ++j)
            {
                ++st.comparisons;
                if (less(a[j], a[minIdx])) minIdx = j;
            }
            if (minIdx != i)
            {
                swap(a[i], a[minIdx]);
                ++st.swaps;
            }
        }
    }

    // ---------- 3) Insertion Sort ----------
    // Builds the sorted part one element at a time (like sorting playing cards).
    template <typename T, typename Less>
    void insertionSort(vector<T> &a, Less less, Stats &st)
    {
        int n = static_cast<int>(a.size());
        for (int i = 1; i < n; ++i)
        {
            T key = a[i];
            int j = i - 1;
            while (j >= 0)
            {
                ++st.comparisons;
                if (!less(key, a[j])) break;
                a[j + 1] = a[j]; // shift right
                ++st.swaps;
                --j;
            }
            a[j + 1] = key;
        }
    }

    // ---------- 4) Merge Sort (Divide and Conquer) ----------
    template <typename T, typename Less>
    void mergeParts(vector<T> &a, vector<T> &tmp, int lo, int mid, int hi, Less &less, Stats &st)
    {
        int i = lo, j = mid + 1, k = lo;
        while (i <= mid && j <= hi)
        {
            ++st.comparisons;
            // "!less(right,left)" keeps equal elements in original order -> stable
            if (!less(a[j], a[i])) tmp[k++] = a[i++];
            else                   tmp[k++] = a[j++];
            ++st.swaps;
        }
        while (i <= mid) { tmp[k++] = a[i++]; ++st.swaps; }
        while (j <= hi)  { tmp[k++] = a[j++]; ++st.swaps; }
        for (int x = lo; x <= hi; ++x) a[x] = tmp[x];
    }

    template <typename T, typename Less>
    void mergeSortRec(vector<T> &a, vector<T> &tmp, int lo, int hi, Less &less, Stats &st)
    {
        if (lo >= hi) return;
        int mid = lo + (hi - lo) / 2;
        mergeSortRec(a, tmp, lo, mid, less, st);
        mergeSortRec(a, tmp, mid + 1, hi, less, st);
        mergeParts(a, tmp, lo, mid, hi, less, st);
    }

    template <typename T, typename Less>
    void mergeSort(vector<T> &a, Less less, Stats &st)
    {
        if (a.size() < 2) return;
        vector<T> tmp(a); // working buffer (copy avoids needing a default constructor)
        mergeSortRec(a, tmp, 0, static_cast<int>(a.size()) - 1, less, st);
    }

    // ---------- 5) Quick Sort (Divide and Conquer) ----------
    template <typename T, typename Less>
    void quickSortRec(vector<T> &a, int lo, int hi, Less &less, Stats &st)
    {
        if (lo >= hi) return;

        // Middle element as pivot (avoids the worst case on already-sorted data)
        int mid = lo + (hi - lo) / 2;
        swap(a[mid], a[hi]);
        T pivot = a[hi];

        int i = lo; // boundary of the "smaller than pivot" area
        for (int j = lo; j < hi; ++j)
        {
            ++st.comparisons;
            if (less(a[j], pivot))
            {
                if (i != j) { swap(a[i], a[j]); ++st.swaps; }
                ++i;
            }
        }
        if (i != hi) { swap(a[i], a[hi]); ++st.swaps; }

        quickSortRec(a, lo, i - 1, less, st);
        quickSortRec(a, i + 1, hi, less, st);
    }

    template <typename T, typename Less>
    void quickSort(vector<T> &a, Less less, Stats &st)
    {
        if (a.size() < 2) return;
        quickSortRec(a, 0, static_cast<int>(a.size()) - 1, less, st);
    }

    // Chooses the algorithm at run time, fills in the statistics (including time)
    template <typename T, typename Less>
    void run(Algo algo, vector<T> &a, Less less, Stats &st)
    {
        st.reset();
        Timer t;
        switch (algo)
        {
        case Algo::Bubble:    bubbleSort(a, less, st);    break;
        case Algo::Selection: selectionSort(a, less, st); break;
        case Algo::Insertion: insertionSort(a, less, st); break;
        case Algo::Merge:     mergeSort(a, less, st);     break;
        case Algo::Quick:     quickSort(a, less, st);     break;
        }
        st.microseconds = t.elapsedMicroseconds();
    }
} // namespace Sorting

// =====================================================================
//  PART 3 : SEARCHING ALGORITHMS  (generic)
// =====================================================================
namespace Searching
{
    // ---------- 1) Linear (Sequential) Search ----------
    // Checks every element one by one. Works on unsorted data. O(n)
    // "match(x)" returns true when x is the item we are looking for.
    // Returns the index of the first match, or -1.
    template <typename T, typename Pred>
    int linearSearch(const vector<T> &a, Pred match, Stats &st)
    {
        for (int i = 0; i < static_cast<int>(a.size()); ++i)
        {
            ++st.comparisons;
            if (match(a[i])) return i;
        }
        return -1;
    }

    // ---------- 2) Binary Search ----------
    // Needs data SORTED by the key. Halves the search area each step. O(log n)
    // "keyOf(x)" extracts the key (e.g. the ID) from an element.
    template <typename T, typename Key, typename KeyFn>
    int binarySearch(const vector<T> &a, const Key &key, KeyFn keyOf, Stats &st)
    {
        int lo = 0, hi = static_cast<int>(a.size()) - 1;
        while (lo <= hi)
        {
            int mid = lo + (hi - lo) / 2; // avoids integer overflow of (lo+hi)/2
            ++st.comparisons;             // one three-way comparison per round
            Key k = keyOf(a[mid]);
            if (k == key) return mid;
            if (k < key)  lo = mid + 1;   // search right half
            else          hi = mid - 1;   // search left half
        }
        return -1;
    }
} // namespace Searching

// =====================================================================
//  PART 4 : INPUT / OUTPUT UTILITIES
// =====================================================================
namespace Util
{
    inline string trim(const string &s)
    {
        size_t b = s.find_first_not_of(" \t\r\n");
        if (b == string::npos) return "";
        size_t e = s.find_last_not_of(" \t\r\n");
        return s.substr(b, e - b + 1);
    }

    inline string toLower(string s)
    {
        for (char &c : s) c = static_cast<char>(tolower(static_cast<unsigned char>(c)));
        return s;
    }

    // Case-insensitive "contains" used for partial name search
    inline bool containsIgnoreCase(const string &text, const string &part)
    {
        return toLower(text).find(toLower(part)) != string::npos;
    }

    // Cuts long text so the table columns stay aligned
    inline string fit(const string &s, size_t width)
    {
        if (s.size() <= width) return s;
        return s.substr(0, width - 2) + "..";
    }

    inline void line(char c = '-', int n = 78) { cout << string(n, c) << "\n"; }

    inline void title(const string &t)
    {
        cout << "\n";
        line('=');
        cout << "  " << t << "\n";
        line('=');
    }

    inline string readLine(const string &prompt, bool allowEmpty = false)
    {
        while (true)
        {
            cout << prompt;
            string s;
            if (!getline(cin, s)) throw EndOfInput();
            s = trim(s);
            if (!s.empty() || allowEmpty) return s;
            cout << "  [!] This field cannot be empty.\n";
        }
    }

    inline int readInt(const string &prompt, int lo, int hi)
    {
        while (true)
        {
            string s = readLine(prompt);
            char *end = nullptr;
            long v = strtol(s.c_str(), &end, 10);
            if (*end == '\0' && v >= lo && v <= hi) return static_cast<int>(v);
            cout << "  [!] Please enter a whole number between " << lo << " and " << hi << ".\n";
        }
    }

    inline string readGender()
    {
        while (true)
        {
            string g = toLower(readLine("Enter Gender (M/F/O)   : "));
            if (g == "m" || g == "male")   return "Male";
            if (g == "f" || g == "female") return "Female";
            if (g == "o" || g == "other")  return "Other";
            cout << "  [!] Enter M, F or O.\n";
        }
    }

    inline string readPhone()
    {
        while (true)
        {
            string p = readLine("Enter Phone           : ");
            size_t start = (p[0] == '+') ? 1 : 0;
            bool ok = p.size() - start >= 7 && p.size() - start <= 15;
            for (size_t i = start; i < p.size() && ok; ++i)
                if (!isdigit(static_cast<unsigned char>(p[i]))) ok = false;
            if (ok) return p;
            cout << "  [!] Phone must contain 7-15 digits (optional leading +).\n";
        }
    }

    // Accepts DD-MM-YYYY and checks that the date really exists
    inline bool validDate(const string &d)
    {
        if (d.size() != 10 || d[2] != '-' || d[5] != '-') return false;
        for (int i : {0, 1, 3, 4, 6, 7, 8, 9})
            if (!isdigit(static_cast<unsigned char>(d[i]))) return false;
        int day = stoi(d.substr(0, 2)), month = stoi(d.substr(3, 2)), year = stoi(d.substr(6, 4));
        if (year < 2000 || year > 2100 || month < 1 || month > 12 || day < 1) return false;
        int days[] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
        bool leap = (year % 4 == 0 && year % 100 != 0) || (year % 400 == 0);
        if (leap) days[1] = 29;
        return day <= days[month - 1];
    }

    inline string readDate()
    {
        while (true)
        {
            string d = readLine("Appointment Date (DD-MM-YYYY) : ");
            if (validDate(d)) return d;
            cout << "  [!] Invalid date. Example: 25-12-2026\n";
        }
    }

    inline bool confirm(const string &question)
    {
        while (true)
        {
            string a = toLower(readLine(question + " (y/n): "));
            if (a == "y" || a == "yes") return true;
            if (a == "n" || a == "no")  return false;
        }
    }

    inline void printStats(const Stats &st)
    {
        cout << "  -> Comparisons: " << st.comparisons
             << " | Swaps/Moves: " << st.swaps
             << " | Time: " << fixed << setprecision(2) << st.microseconds << " us\n";
    }
} // namespace Util

// =====================================================================
//  PART 5 : ENTITY CLASSES
// =====================================================================
class Patient
{
    int id_;
    string name_;
    int age_;
    string gender_;
    string disease_;
    string phone_;

public:
    Patient(int id, string name, int age, string gender, string disease, string phone)
        : id_(id), name_(move(name)), age_(age), gender_(move(gender)),
          disease_(move(disease)), phone_(move(phone)) {}

    int id() const { return id_; }
    const string &name() const { return name_; }
    int age() const { return age_; }
    const string &gender() const { return gender_; }
    const string &disease() const { return disease_; }
    const string &phone() const { return phone_; }
};

class Doctor
{
    int id_;
    string name_;
    string specialist_;
    int room_;

public:
    Doctor(int id, string name, string specialist, int room)
        : id_(id), name_(move(name)), specialist_(move(specialist)), room_(room) {}

    int id() const { return id_; }
    const string &name() const { return name_; }
    const string &specialist() const { return specialist_; }
    int room() const { return room_; }
};

struct Appointment
{
    int patientId;
    int doctorId;
    string date;
};

// =====================================================================
//  PART 6 : HOSPITAL SYSTEM (main logic)
// =====================================================================
class HospitalSystem
{
    vector<Patient> patients_;
    vector<Doctor> doctors_;
    vector<Appointment> appointments_;

    // ---------------- helper lookups ----------------
    int patientIndex(int id) const
    {
        Stats dummy;
        return Searching::linearSearch(patients_, [id](const Patient &p) { return p.id() == id; }, dummy);
    }

    int doctorIndex(int id) const
    {
        Stats dummy;
        return Searching::linearSearch(doctors_, [id](const Doctor &d) { return d.id() == id; }, dummy);
    }

    // ---------------- table printing ----------------
    static void printPatientTable(const vector<Patient> &list)
    {
        cout << left << setw(6) << "ID" << setw(22) << "Name" << setw(6) << "Age"
             << setw(9) << "Gender" << setw(18) << "Disease" << setw(16) << "Phone" << "\n";
        Util::line();
        for (const Patient &p : list)
            cout << left << setw(6) << p.id() << setw(22) << Util::fit(p.name(), 21)
                 << setw(6) << p.age() << setw(9) << p.gender()
                 << setw(18) << Util::fit(p.disease(), 17) << setw(16) << p.phone() << "\n";
    }

    static void printDoctorTable(const vector<Doctor> &list)
    {
        cout << left << setw(6) << "ID" << setw(24) << "Name" << setw(24) << "Specialist"
             << setw(8) << "Room" << "\n";
        Util::line();
        for (const Doctor &d : list)
            cout << left << setw(6) << d.id() << setw(24) << Util::fit(d.name(), 23)
                 << setw(24) << Util::fit(d.specialist(), 23) << setw(8) << d.room() << "\n";
    }

    static Sorting::Algo chooseAlgorithm()
    {
        cout << "\nChoose Sorting Algorithm:\n"
             << "  1. Bubble Sort\n  2. Selection Sort\n  3. Insertion Sort\n"
             << "  4. Merge Sort\n  5. Quick Sort\n";
        return static_cast<Sorting::Algo>(Util::readInt("Algorithm (1-5): ", 1, 5));
    }

public:
    // =============== PATIENT MODULE ===============
    void addPatient()
    {
        Util::title("ADD PATIENT");
        int id = Util::readInt("Enter Patient ID       : ", 1, 999999);
        if (patientIndex(id) != -1)
        {
            cout << "  [!] A patient with this ID already exists.\n";
            return;
        }
        string name = Util::readLine("Enter Name             : ");
        int age = Util::readInt("Enter Age              : ", 0, 130);
        string gender = Util::readGender();
        string disease = Util::readLine("Enter Disease          : ");
        string phone = Util::readPhone();

        patients_.emplace_back(id, name, age, gender, disease, phone);
        cout << "\n  Patient added successfully.\n";
    }

    void displayPatients() const
    {
        if (patients_.empty()) { cout << "\n  No patient found.\n"; return; }
        Util::title("PATIENT LIST");
        printPatientTable(patients_);
    }

    void searchPatient() const
    {
        if (patients_.empty()) { cout << "\n  No patient found.\n"; return; }
        Util::title("SEARCH PATIENT");
        cout << "  1. By ID   - Linear Search\n"
             << "  2. By ID   - Binary Search (data is sorted first)\n"
             << "  3. By Name - Linear Search (partial, case-insensitive)\n";
        int ch = Util::readInt("Choice (1-3): ", 1, 3);

        Stats st;
        vector<Patient> result;

        if (ch == 1 || ch == 2)
        {
            int id = Util::readInt("Enter Patient ID: ", 1, 999999);
            int idx;
            if (ch == 1)
            {
                Timer t;
                idx = Searching::linearSearch(patients_, [id](const Patient &p) { return p.id() == id; }, st);
                st.microseconds = t.elapsedMicroseconds();
                if (idx != -1) result.push_back(patients_[idx]);
            }
            else
            {
                // Binary search REQUIRES sorted data -> sort a copy by ID first
                vector<Patient> sorted = patients_;
                Stats sortStats;
                Sorting::run(Sorting::Algo::Merge, sorted,
                             [](const Patient &a, const Patient &b) { return a.id() < b.id(); }, sortStats);
                cout << "  (Copy sorted by ID using Merge Sort first)\n";
                Timer t;
                idx = Searching::binarySearch(sorted, id, [](const Patient &p) { return p.id(); }, st);
                st.microseconds = t.elapsedMicroseconds();
                if (idx != -1) result.push_back(sorted[idx]);
            }
        }
        else
        {
            string part = Util::readLine("Enter name (or part of it): ");
            Timer t;
            for (const Patient &p : patients_)
            {
                ++st.comparisons;
                if (Util::containsIgnoreCase(p.name(), part)) result.push_back(p);
            }
            st.microseconds = t.elapsedMicroseconds();
        }

        if (result.empty()) cout << "\n  Patient not found.\n";
        else
        {
            cout << "\n  " << result.size() << " patient(s) found:\n";
            printPatientTable(result);
        }
        Util::printStats(st);
    }

    void sortPatients()
    {
        if (patients_.size() < 2) { cout << "\n  Need at least 2 patients to sort.\n"; return; }
        Util::title("SORT PATIENTS");
        cout << "  Sort by:  1. ID   2. Name   3. Age\n";
        int field = Util::readInt("Field (1-3): ", 1, 3);
        cout << "  Order:    1. Ascending   2. Descending\n";
        bool asc = Util::readInt("Order (1-2): ", 1, 2) == 1;
        Sorting::Algo algo = chooseAlgorithm();

        auto base = [field](const Patient &a, const Patient &b)
        {
            if (field == 1) return a.id() < b.id();
            if (field == 2) return Util::toLower(a.name()) < Util::toLower(b.name());
            return a.age() < b.age();
        };
        auto cmp = [&base, asc](const Patient &a, const Patient &b)
        { return asc ? base(a, b) : base(b, a); };

        Stats st;
        Sorting::run(algo, patients_, cmp, st);

        cout << "\n  Sorted using " << Sorting::name(algo) << "  [" << Sorting::complexity(algo) << "]\n";
        printPatientTable(patients_);
        Util::printStats(st);
    }

    void deletePatient()
    {
        if (patients_.empty()) { cout << "\n  No patient found.\n"; return; }
        Util::title("DELETE PATIENT");
        int id = Util::readInt("Enter Patient ID to delete: ", 1, 999999);
        int idx = patientIndex(id);
        if (idx == -1) { cout << "\n  Patient not found.\n"; return; }

        if (!Util::confirm("Delete \"" + patients_[idx].name() + "\" and their appointments?")) return;

        patients_.erase(patients_.begin() + idx);

        // Remove appointments of this patient as well (keeps data consistent)
        vector<Appointment> kept;
        for (const Appointment &a : appointments_)
            if (a.patientId != id) kept.push_back(a);
        appointments_ = kept;

        cout << "\n  Patient deleted successfully.\n";
    }

    // =============== DOCTOR MODULE ===============
    void addDoctor()
    {
        Util::title("ADD DOCTOR");
        int id = Util::readInt("Enter Doctor ID        : ", 1, 999999);
        if (doctorIndex(id) != -1)
        {
            cout << "  [!] A doctor with this ID already exists.\n";
            return;
        }
        string name = Util::readLine("Enter Doctor Name      : ");
        string spec = Util::readLine("Enter Specialist       : ");
        int room = Util::readInt("Enter Room Number      : ", 1, 9999);

        doctors_.emplace_back(id, name, spec, room);
        cout << "\n  Doctor added successfully.\n";
    }

    void displayDoctors() const
    {
        if (doctors_.empty()) { cout << "\n  No doctor found.\n"; return; }
        Util::title("DOCTOR LIST");
        printDoctorTable(doctors_);
    }

    void searchDoctor() const
    {
        if (doctors_.empty()) { cout << "\n  No doctor found.\n"; return; }
        Util::title("SEARCH DOCTOR");
        cout << "  1. By ID         - Linear Search\n"
             << "  2. By ID         - Binary Search (data is sorted first)\n"
             << "  3. By Specialist - Linear Search (partial, case-insensitive)\n";
        int ch = Util::readInt("Choice (1-3): ", 1, 3);

        Stats st;
        vector<Doctor> result;

        if (ch == 1 || ch == 2)
        {
            int id = Util::readInt("Enter Doctor ID: ", 1, 999999);
            int idx;
            if (ch == 1)
            {
                Timer t;
                idx = Searching::linearSearch(doctors_, [id](const Doctor &d) { return d.id() == id; }, st);
                st.microseconds = t.elapsedMicroseconds();
                if (idx != -1) result.push_back(doctors_[idx]);
            }
            else
            {
                vector<Doctor> sorted = doctors_;
                Stats sortStats;
                Sorting::run(Sorting::Algo::Merge, sorted,
                             [](const Doctor &a, const Doctor &b) { return a.id() < b.id(); }, sortStats);
                cout << "  (Copy sorted by ID using Merge Sort first)\n";
                Timer t;
                idx = Searching::binarySearch(sorted, id, [](const Doctor &d) { return d.id(); }, st);
                st.microseconds = t.elapsedMicroseconds();
                if (idx != -1) result.push_back(sorted[idx]);
            }
        }
        else
        {
            string part = Util::readLine("Enter specialist (or part of it): ");
            Timer t;
            for (const Doctor &d : doctors_)
            {
                ++st.comparisons;
                if (Util::containsIgnoreCase(d.specialist(), part)) result.push_back(d);
            }
            st.microseconds = t.elapsedMicroseconds();
        }

        if (result.empty()) cout << "\n  Doctor not found.\n";
        else
        {
            cout << "\n  " << result.size() << " doctor(s) found:\n";
            printDoctorTable(result);
        }
        Util::printStats(st);
    }

    void sortDoctors()
    {
        if (doctors_.size() < 2) { cout << "\n  Need at least 2 doctors to sort.\n"; return; }
        Util::title("SORT DOCTORS");
        cout << "  Sort by:  1. ID   2. Name   3. Room\n";
        int field = Util::readInt("Field (1-3): ", 1, 3);
        cout << "  Order:    1. Ascending   2. Descending\n";
        bool asc = Util::readInt("Order (1-2): ", 1, 2) == 1;
        Sorting::Algo algo = chooseAlgorithm();

        auto base = [field](const Doctor &a, const Doctor &b)
        {
            if (field == 1) return a.id() < b.id();
            if (field == 2) return Util::toLower(a.name()) < Util::toLower(b.name());
            return a.room() < b.room();
        };
        auto cmp = [&base, asc](const Doctor &a, const Doctor &b)
        { return asc ? base(a, b) : base(b, a); };

        Stats st;
        Sorting::run(algo, doctors_, cmp, st);

        cout << "\n  Sorted using " << Sorting::name(algo) << "  [" << Sorting::complexity(algo) << "]\n";
        printDoctorTable(doctors_);
        Util::printStats(st);
    }

    void deleteDoctor()
    {
        if (doctors_.empty()) { cout << "\n  No doctor found.\n"; return; }
        Util::title("DELETE DOCTOR");
        int id = Util::readInt("Enter Doctor ID to delete: ", 1, 999999);
        int idx = doctorIndex(id);
        if (idx == -1) { cout << "\n  Doctor not found.\n"; return; }

        if (!Util::confirm("Delete \"" + doctors_[idx].name() + "\" and their appointments?")) return;

        doctors_.erase(doctors_.begin() + idx);
        vector<Appointment> kept;
        for (const Appointment &a : appointments_)
            if (a.doctorId != id) kept.push_back(a);
        appointments_ = kept;

        cout << "\n  Doctor deleted successfully.\n";
    }

    // =============== APPOINTMENT MODULE ===============
    void bookAppointment()
    {
        Util::title("BOOK APPOINTMENT");
        if (patients_.empty() || doctors_.empty())
        {
            cout << "  [!] Add at least one patient and one doctor first.\n";
            return;
        }
        int pid = Util::readInt("Enter Patient ID : ", 1, 999999);
        int pIdx = patientIndex(pid);
        if (pIdx == -1) { cout << "  [!] Patient not found.\n"; return; }

        int did = Util::readInt("Enter Doctor ID  : ", 1, 999999);
        int dIdx = doctorIndex(did);
        if (dIdx == -1) { cout << "  [!] Doctor not found.\n"; return; }

        string date = Util::readDate();

        for (const Appointment &a : appointments_)
            if (a.patientId == pid && a.doctorId == did && a.date == date)
            {
                cout << "  [!] This appointment already exists.\n";
                return;
            }

        appointments_.push_back({pid, did, date});
        cout << "\n  Appointment booked: " << patients_[pIdx].name()
             << " with " << doctors_[dIdx].name() << " on " << date << ".\n";
    }

    void displayAppointments() const
    {
        if (appointments_.empty()) { cout << "\n  No appointment found.\n"; return; }
        Util::title("APPOINTMENT LIST");
        cout << left << setw(12) << "Date" << setw(10) << "Pat. ID" << setw(22) << "Patient"
             << setw(10) << "Doc. ID" << setw(22) << "Doctor" << "\n";
        Util::line();
        for (const Appointment &a : appointments_)
        {
            int pi = patientIndex(a.patientId), di = doctorIndex(a.doctorId);
            cout << left << setw(12) << a.date << setw(10) << a.patientId
                 << setw(22) << (pi != -1 ? Util::fit(patients_[pi].name(), 21) : "-")
                 << setw(10) << a.doctorId
                 << setw(22) << (di != -1 ? Util::fit(doctors_[di].name(), 21) : "-") << "\n";
        }
    }

    // =============== REPORTS ===============
    void statistics() const
    {
        Util::title("HOSPITAL STATISTICS");
        cout << "  Total Patients     : " << patients_.size() << "\n"
             << "  Total Doctors      : " << doctors_.size() << "\n"
             << "  Total Appointments : " << appointments_.size() << "\n";
        if (!patients_.empty())
        {
            double sum = 0;
            for (const Patient &p : patients_) sum += p.age();
            cout << "  Average Patient Age: " << fixed << setprecision(1) << sum / patients_.size() << "\n";
        }
    }

    // Compares all sorting algorithms and both searching algorithms on random data
    void algorithmComparison() const
    {
        Util::title("ALGORITHM COMPARISON (BENCHMARK)");
        int n = Util::readInt("Number of random elements (10-5000): ", 10, 5000);

        mt19937 rng(12345); // fixed seed -> same data every run
        uniform_int_distribution<int> dist(1, 100000);
        vector<int> data(n);
        for (int &x : data) x = dist(rng);

        auto less = [](int a, int b) { return a < b; };

        cout << "\n  Sorting " << n << " random integers:\n\n";
        cout << left << setw(18) << "  Algorithm" << right << setw(14) << "Comparisons"
             << setw(14) << "Swaps/Moves" << setw(14) << "Time (us)" << "\n";
        Util::line();

        vector<int> sortedCopy;
        for (int a = 1; a <= 5; ++a)
        {
            auto algo = static_cast<Sorting::Algo>(a);
            vector<int> copy = data;
            Stats st;
            Sorting::run(algo, copy, less, st);
            cout << left << setw(18) << ("  " + Sorting::name(algo)) << right << setw(14) << st.comparisons
                 << setw(14) << st.swaps << setw(14) << fixed << setprecision(1) << st.microseconds << "\n";
            sortedCopy = copy;
        }

        // Search for the LAST element of the original data (bad case for linear search)
        int target = data.back();
        Stats lin, bin;
        Searching::linearSearch(data, [target](int x) { return x == target; }, lin);
        Searching::binarySearch(sortedCopy, target, [](int x) { return x; }, bin);

        cout << "\n  Searching for value " << target << " in " << n << " elements:\n";
        Util::line();
        cout << "  Linear Search (unsorted data) : " << lin.comparisons << " comparisons\n"
             << "  Binary Search (sorted data)   : " << bin.comparisons << " comparisons\n";
    }

    // =============== DEMO DATA ===============
    void loadSampleData()
    {
        struct P { int id; const char *n; int age; const char *g; const char *d; const char *ph; };
        const P ps[] = {
            {105, "Rahim Uddin",    45, "Male",   "Diabetes",     "01711000001"},
            {102, "Nusrat Jahan",   28, "Female", "Migraine",     "01711000002"},
            {108, "Tanvir Ahmed",   33, "Male",   "Fracture",     "01711000003"},
            {101, "Karima Begum",   61, "Female", "Hypertension", "01711000004"},
            {107, "Sadia Islam",    19, "Female", "Typhoid",      "01711000005"},
            {103, "Mehedi Hasan",   52, "Male",   "Asthma",       "01711000006"},
            {106, "Farhana Akter",  37, "Female", "Dengue",       "01711000007"},
            {104, "Abdul Karim",    70, "Male",   "Arthritis",    "01711000008"}};
        struct D { int id; const char *n; const char *s; int r; };
        const D ds[] = {
            {12, "Dr. Rafiqul Islam", "Cardiology",   101},
            {11, "Dr. Shirin Sultana", "Neurology",   205},
            {15, "Dr. Anwar Hossain", "Orthopedics",  110},
            {13, "Dr. Maliha Rahman", "Medicine",     102},
            {14, "Dr. Kamal Uddin",   "Pediatrics",   301}};

        int addedP = 0, addedD = 0;
        for (const P &p : ps)
            if (patientIndex(p.id) == -1) { patients_.emplace_back(p.id, p.n, p.age, p.g, p.d, p.ph); ++addedP; }
        for (const D &d : ds)
            if (doctorIndex(d.id) == -1) { doctors_.emplace_back(d.id, d.n, d.s, d.r); ++addedD; }

        const Appointment aps[] = {{101, 12, "15-01-2027"}, {102, 11, "16-01-2027"},
                                   {108, 15, "17-01-2027"}, {103, 13, "18-01-2027"}};
        for (const Appointment &a : aps)
            if (patientIndex(a.patientId) != -1 && doctorIndex(a.doctorId) != -1)
                appointments_.push_back(a);

        cout << "\n  Sample data loaded: " << addedP << " patients, " << addedD
             << " doctors, " << (sizeof(aps) / sizeof(aps[0])) << " appointments.\n"
             << "  (IDs are intentionally unsorted so you can demonstrate sorting.)\n";
    }
};

// =====================================================================
//  PART 7 : MENU AND MAIN
// =====================================================================
static void showMenu()
{
    cout << "\n";
    Util::line('=', 50);
    cout << "          HOSPITAL MANAGEMENT SYSTEM\n";
    Util::line('=', 50);
    cout << "  --- Patients ---\n"
         << "   1. Add Patient        2. Display Patients\n"
         << "   3. Search Patient     4. Sort Patients\n"
         << "   5. Delete Patient\n"
         << "  --- Doctors ---\n"
         << "   6. Add Doctor         7. Display Doctors\n"
         << "   8. Search Doctor      9. Sort Doctors\n"
         << "  10. Delete Doctor\n"
         << "  --- Appointments ---\n"
         << "  11. Book Appointment  12. Display Appointments\n"
         << "  --- Reports & Tools ---\n"
         << "  13. Statistics        14. Algorithm Comparison\n"
         << "  15. Load Sample Data\n"
         << "   0. Exit\n";
    Util::line('=', 50);
}

int main()
{
    HospitalSystem hospital;

    try
    {
        while (true)
        {
            showMenu();
            int choice = Util::readInt("Enter your choice: ", 0, 15);

            switch (choice)
            {
            case 1:  hospital.addPatient();          break;
            case 2:  hospital.displayPatients();     break;
            case 3:  hospital.searchPatient();       break;
            case 4:  hospital.sortPatients();        break;
            case 5:  hospital.deletePatient();       break;
            case 6:  hospital.addDoctor();           break;
            case 7:  hospital.displayDoctors();      break;
            case 8:  hospital.searchDoctor();        break;
            case 9:  hospital.sortDoctors();         break;
            case 10: hospital.deleteDoctor();        break;
            case 11: hospital.bookAppointment();     break;
            case 12: hospital.displayAppointments(); break;
            case 13: hospital.statistics();          break;
            case 14: hospital.algorithmComparison(); break;
            case 15: hospital.loadSampleData();      break;
            case 0:
                cout << "\nThank you for using the Hospital Management System.\n";
                return 0; // vectors free their memory automatically (RAII)
            }
        }
    }
    catch (const EndOfInput &)
    {
        cout << "\n\nInput ended. Program closed.\n";
    }
    return 0;
}
