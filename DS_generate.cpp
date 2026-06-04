#include <iostream>
#include <fstream>
#include <string>
#include <random>
#include <iomanip>
#include <sstream>
#include <ctime>

// ====== Данные для генерации ======

static const char* SURNAMES_M[] = {
    "Иванов", "Смирнов", "Кузнецов", "Попов", "Соколов",
    "Лебедев", "Козлов", "Новиков", "Морозов", "Петров",
    "Волков", "Соловьёв", "Васильев", "Зайцев", "Павлов",
    "Семёнов", "Голубев", "Виноградов", "Богданов", "Воробьёв",
    "Фёдоров", "Михайлов", "Беляев", "Тарасов", "Белов",
    "Комаров", "Орлов", "Киселёв", "Макаров", "Андреев"
};
static const int SURNAMES_M_CNT = 30;

static const char* NAMES_M[] = {
    "Алексей", "Дмитрий", "Максим", "Сергей", "Андрей",
    "Александр", "Михаил", "Иван", "Артём", "Кирилл",
    "Никита", "Роман", "Илья", "Владимир", "Павел",
    "Евгений", "Виктор", "Олег", "Тимур", "Антон",
    "Василий", "Геннадий", "Денис", "Юрий", "Леонид"
};
static const int NAMES_M_CNT = 25;

static const char* NAMES_F[] = {
    "Анна", "Мария", "Екатерина", "Наталья", "Ольга",
    "Елена", "Татьяна", "Ирина", "Светлана", "Дарья",
    "Юлия", "Анастасия", "Марина", "Людмила", "Алина",
    "Ксения", "Валерия", "Виктория", "Надежда", "Оксана",
    "Галина", "Тамара", "Вера", "Зинаида", "Лариса"
};
static const int NAMES_F_CNT = 25;

static const char* PATRONYMICS_M[] = {
    "Алексеевич", "Дмитриевич", "Максимович", "Сергеевич",
    "Андреевич", "Александрович", "Михайлович", "Иванович",
    "Артёмович", "Кириллович", "Никитич", "Романович",
    "Ильич", "Владимирович", "Павлович", "Евгеньевич",
    "Викторович", "Олегович", "Тимурович", "Антонович",
    "Васильевич", "Геннадьевич", "Денисович", "Юрьевич"
};
static const int PATRONYMICS_M_CNT = 24;

static const char* PATRONYMICS_F[] = {
    "Алексеевна", "Дмитриевна", "Максимовна", "Сергеевна",
    "Андреевна", "Александровна", "Михайловна", "Ивановна",
    "Артёмовна", "Кирилловна", "Никитична", "Романовна",
    "Ильинична", "Владимировна", "Павловна", "Евгеньевна",
    "Викторовна", "Олеговна", "Тимуровна", "Антоновна",
    "Васильевна", "Геннадьевна", "Денисовна", "Юрьевна"
};
static const int PATRONYMICS_F_CNT = 24;

// Коды авиакомпаний + диапазон номеров рейсов
// Диапазон 1..2999 -> ~24 000 уникальных рейсов на 1 000 000 записей
// => каждый рейс встречается ~40 раз (удобно для поиска всех вхождений)
struct AirlineInfo { const char* code; int numMin; int numMax; };
static const AirlineInfo AIRLINES[] = {
    {"SU",  100, 2999},
    {"S7",    1, 2999},
    {"UT",  100, 2499},
    {"DP",  200, 2799},
    {"5N",  100, 1999},
    {"U6",  100, 2799},
    {"N4", 1000, 2999},
    {"YC",  100, 1399}
};
static const int AIRLINES_CNT = 8;

static std::mt19937 rng;

static int randRange(int lo, int hi) {
    return std::uniform_int_distribution<int>(lo, hi)(rng);
}

template<typename T>
static const T& pick(const T* arr, int cnt) {
    return arr[randRange(0, cnt - 1)];
}

static bool leapYear(int y) {
    return (y % 4 == 0 && y % 100 != 0) || (y % 400 == 0);
}

static int daysIn(int month, int year) {
    const int d[] = { 0,31,28,31,30,31,30,31,31,30,31,30,31 };
    return (month == 2 && leapYear(year)) ? 29 : d[month];
}

static std::string formatDMY(int d, int m, int y) {
    std::ostringstream buf;
    buf << std::setfill('0')
        << std::setw(2) << d << '.'
        << std::setw(2) << m << '.'
        << y;
    return buf.str();
}

static std::string genFlightDate() {
    int y = randRange(2019, 2024);
    int m = randRange(1, 12);
    int d = randRange(1, daysIn(m, y));
    return formatDMY(d, m, y);
}

static std::string genFlightNumber() {
    const AirlineInfo& al = pick(AIRLINES, AIRLINES_CNT);
    int num = randRange(al.numMin, al.numMax);
    std::ostringstream buf;
    buf << al.code << std::setfill('0') << std::setw(4) << num;
    return buf.str();
}

static std::string genSeat() {
    std::ostringstream buf;
    buf << randRange(1, 45) << (char)('A' + randRange(0, 5));
    return buf.str();
}

static std::string toFeminine(const std::string& surname) {
    auto ends = [&](const std::string& s) {
        return surname.size() >= s.size() &&
            surname.compare(surname.size() - s.size(), s.size(), s) == 0;
        };
    if (ends("ёв")) return surname + "а";
    if (ends("ов")) return surname + "а";
    if (ends("ев")) return surname + "а";
    if (ends("ин")) return surname + "а";
    return surname + "а";
}

static std::string genPassengerFIO() {
    bool male = randRange(0, 1) == 1;
    std::string surname(pick(SURNAMES_M, SURNAMES_M_CNT));
    if (!male) surname = toFeminine(surname);

    const char* firstName = male ? pick(NAMES_M, NAMES_M_CNT)
        : pick(NAMES_F, NAMES_F_CNT);
    const char* patronymic = male ? pick(PATRONYMICS_M, PATRONYMICS_M_CNT)
        : pick(PATRONYMICS_F, PATRONYMICS_F_CNT);

    return surname + " " + firstName + " " + patronymic;
}

int main() {
    rng.seed(std::random_device{}());

    const int   TOTAL_RECORDS = 1000000;
    const char* OUT_FILE = "flights_data.csv";

    std::ofstream out(OUT_FILE);
    if (!out) {
        std::cerr << "Ошибка: не удалось создать файл " << OUT_FILE << "\n";
        return 1;
    }

    out << "flight_number,flight_date,passenger_fio,seat_number\n";

    for (int i = 0; i < TOTAL_RECORDS; ++i) {
        out << genFlightNumber() << ','
            << genFlightDate() << ','
            << genPassengerFIO() << ','
            << genSeat() << '\n';
    }

    out.close();
    std::cout << "Готово: " << OUT_FILE << " (" << TOTAL_RECORDS << " записей)\n";
    return 0;
}