#include <iostream>
#include <string>
#include <vector>
#include <locale>
#include <codecvt>
#include <fstream>
#include <limits>
#include <io.h>
#include <fcntl.h>

#include "json.hpp"

using json = nlohmann::json;

struct Employee {
    int id;
    std::wstring firstName;
    std::wstring lastName;
    std::wstring position;
};

struct Vacancy {
    std::wstring title;
    int total;
    std::wstring description;
};

const std::string EMPLOYEES_FILE = "Employees.json";
const std::string DISMISSED_FILE = "Employees_dissmissed.json";
const std::string VACANCIES_FILE = "Vacancies.json";
const std::string AVAILABLE_FILE = "Available_vacancies.json";

std::wstring utf8ToWstring(const std::string& s) {
    std::wstring_convert<std::codecvt_utf8_utf16<wchar_t>> conv;
    return conv.from_bytes(s);
}

std::string wstringToUtf8(const std::wstring& w) {
    std::wstring_convert<std::codecvt_utf8_utf16<wchar_t>> conv;
    return conv.to_bytes(w);
}

bool fileExists(const std::string& fileName) {
    std::ifstream f(fileName);
    return f.good();
}

bool checkAllFilesExist() {
    if (!fileExists(EMPLOYEES_FILE)) return false;
    if (!fileExists(DISMISSED_FILE)) return false;
    if (!fileExists(VACANCIES_FILE)) return false;
    if (!fileExists(AVAILABLE_FILE)) return false;
    return true;
}

json loadJson(const std::string& fileName) {
    std::ifstream f(fileName);
    if (!f.is_open()) {
        throw std::runtime_error("Не вдалося відкрити файл: " + fileName);
    }
    json j;
    f >> j;
    return j;
}

void saveJson(const std::string& fileName, const json& j) {
    std::ofstream f(fileName);
    if (!f.is_open()) {
        throw std::runtime_error("Не вдалося відкрити файл для запису: " + fileName);
    }
    f << j.dump(4);
}

std::vector<Employee> loadEmployees(const std::string& fileName) {
    std::vector<Employee> result;
    json j = loadJson(fileName);
    if (!j.is_array()) return result;
    for (auto& item : j) {
        Employee e;
        e.id = item.value("id", 0);
        e.firstName = utf8ToWstring(item.value("first_name", ""));
        e.lastName = utf8ToWstring(item.value("last_name", ""));
        e.position = utf8ToWstring(item.value("position", ""));
        result.push_back(e);
    }
    return result;
}

void saveEmployees(const std::string& fileName, const std::vector<Employee>& employees) {
    json j = json::array();
    for (auto& e : employees) {
        json item;
        item["id"] = e.id;
        item["first_name"] = wstringToUtf8(e.firstName);
        item["last_name"] = wstringToUtf8(e.lastName);
        item["position"] = wstringToUtf8(e.position);
        j.push_back(item);
    }
    saveJson(fileName, j);
}

std::vector<Vacancy> loadVacancies(const std::string& fileName) {
    std::vector<Vacancy> result;
    json j = loadJson(fileName);
    if (!j.is_array()) return result;
    for (auto& item : j) {
        Vacancy v;
        v.title = utf8ToWstring(item.value("title", ""));
        v.total = item.value("total", 0);
        v.description = utf8ToWstring(item.value("description", ""));
        result.push_back(v);
    }
    return result;
}

void updateAvailableVacancies() {
    std::vector<Employee> employees = loadEmployees(EMPLOYEES_FILE);
    std::vector<Vacancy> vacancies = loadVacancies(VACANCIES_FILE);
    json j = json::array();
    for (auto& v : vacancies) {
        int occupied = 0;
        for (auto& e : employees) {
            if (e.position == v.title) {
                occupied++;
            }
        }
        int free = v.total - occupied;
        if (free < 0) free = 0;
        json item;
        item["title"] = wstringToUtf8(v.title);
        item["total"] = v.total;
        item["free"] = free;
        j.push_back(item);
    }
    saveJson(AVAILABLE_FILE, j);
}

void pressEnter() {
    std::wstring dummy;
    std::getline(std::wcin, dummy);
}

int generateNewId(const std::vector<Employee>& employees) {
    int maxId = 0;
    for (auto& e : employees) {
        if (e.id > maxId) maxId = e.id;
    }
    return maxId + 1;
}

class Employer {
public:
    void hire();
    void fire(size_t index);
    void fireInteractive();
};

void Employer::hire() {
    try {
        std::vector<Employee> employees = loadEmployees(EMPLOYEES_FILE);
        std::vector<Vacancy> vacancies = loadVacancies(VACANCIES_FILE);
        if (vacancies.empty()) {
            std::wcout << L"Немає доступних вакансій.\n";
            return;
        }
        std::wcout << L"Список вакансій:\n";
        for (size_t i = 0; i < vacancies.size(); ++i) {
            int occupied = 0;
            for (auto& e : employees) {
                if (e.position == vacancies[i].title) {
                    occupied++;
                }
            }
            int free = vacancies[i].total - occupied;
            if (free < 0) free = 0;

            std::wcout << i + 1 << L". " << vacancies[i].title
                << L" (вільних місць: " << free << L")\n";
        }
        std::wcout << L"\nОберіть номер вакансії: ";
        int choice;
        if (!(std::wcin >> choice)) {
            std::wcin.clear();
            std::wcin.ignore(std::numeric_limits<std::streamsize>::max(), L'\n');
            std::wcout << L"Некоректне введення.\n";
            return;
        }
        std::wcin.ignore(std::numeric_limits<std::streamsize>::max(), L'\n');
        if (choice < 1 || static_cast<size_t>(choice) > vacancies.size()) {
            std::wcout << L"Некоректний номер вакансії.\n";
            return;
        }
        Vacancy selected = vacancies[choice - 1];
        int occupied = 0;
        for (auto& e : employees) {
            if (e.position == selected.title) {
                occupied++;
            }
        }
        if (occupied >= selected.total) {
            std::wcout << L"Немає вільних місць для цієї вакансії.\n";
            return;
        }
        Employee e;
        e.id = generateNewId(employees);
        std::wcout << L"Введіть ім'я: ";
        std::getline(std::wcin, e.firstName);
        std::wcout << L"Введіть прізвище: ";
        std::getline(std::wcin, e.lastName);
        e.position = selected.title;
        employees.push_back(e);
        saveEmployees(EMPLOYEES_FILE, employees);
        updateAvailableVacancies();
        std::wcout << L"Працівника прийнято на роботу. ID: " << e.id << L"\n";
    }
    catch (const std::exception& ex) {
        std::wcout << L"Помилка при наймі: " << utf8ToWstring(ex.what()) << L"\n";
    }
}

void Employer::fire(size_t index) {
    try {
        std::vector<Employee> employees = loadEmployees(EMPLOYEES_FILE);
        std::vector<Employee> dismissed = loadEmployees(DISMISSED_FILE);

        if (employees.empty()) {
            std::wcout << L"Немає працівників для звільнення.\n";
            return;
        }
        if (index >= employees.size()) {
            std::wcout << L"Некоректний індекс робочого місця.\n";
            return;
        }

        dismissed.push_back(employees[index]);
        employees.erase(employees.begin() + static_cast<long long>(index));

        saveEmployees(EMPLOYEES_FILE, employees);
        saveEmployees(DISMISSED_FILE, dismissed);
        updateAvailableVacancies();

        std::wcout << L"Працівника звільнено.\n";
    }
    catch (const std::exception& ex) {
        std::wcout << L"Помилка при звільненні: " << utf8ToWstring(ex.what()) << L"\n";
    }
}

void Employer::fireInteractive() {
    try {
        std::vector<Employee> employees = loadEmployees(EMPLOYEES_FILE);
        if (employees.empty()) {
            std::wcout << L"Немає працівників для звільнення.\n";
            return;
        }
        std::wcout << L"Актуальний список працівників:\n";
        for (size_t i = 0; i < employees.size(); ++i) {
            auto& e = employees[i];
            std::wcout << i << L": ID=" << e.id << L", "
                << e.lastName << L" " << e.firstName
                << L", посада: " << e.position << L"\n";
        }
        std::wcout << L"\nВведіть індекс робочого місця для звільнення: ";
        size_t idx;
        if (!(std::wcin >> idx)) {
            std::wcin.clear();
            std::wcin.ignore(std::numeric_limits<std::streamsize>::max(), L'\n');
            std::wcout << L"Некоректне введення.\n";
            return;
        }
        std::wcin.ignore(std::numeric_limits<std::streamsize>::max(), L'\n');
        fire(idx);
    }
    catch (const std::exception& ex) {
        std::wcout << L"Помилка при читанні списку працівників: "
            << utf8ToWstring(ex.what()) << L"\n";
    }
}

void showEmployees() {
    try {
        std::vector<Employee> employees = loadEmployees(EMPLOYEES_FILE);
        if (employees.empty()) {
            std::wcout << L"Немає працевлаштованих працівників.\n";
            return;
        }
        std::wcout << L"Актуальний список працевлаштованих:\n";
        for (auto& e : employees) {
            std::wcout << L"ID: " << e.id << L", " << e.lastName << L" "
                << e.firstName << L", посада: " << e.position << L"\n";
        }
    }
    catch (const std::exception& ex) {
        std::wcout << L"Помилка при читанні списку: "
            << utf8ToWstring(ex.what()) << L"\n";
    }
}

void showDismissed() {
    try {
        std::vector<Employee> dismissed = loadEmployees(DISMISSED_FILE);
        if (dismissed.empty()) {
            std::wcout << L"Список звільнених порожній.\n";
            return;
        }
        std::wcout << L"Список звільнених працівників:\n";
        for (auto& e : dismissed) {
            std::wcout << L"ID: " << e.id << L", " << e.lastName << L" "
                << e.firstName << L", посада: " << e.position << L"\n";
        }
    }
    catch (const std::exception& ex) {
        std::wcout << L"Помилка при читанні списку звільнених: "
            << utf8ToWstring(ex.what()) << L"\n";
    }
}

void showAvailableVacancies() {
    try {
        updateAvailableVacancies();
        json j = loadJson(AVAILABLE_FILE);
        if (!j.is_array() || j.empty()) {
            std::wcout << L"Немає даних по доступних вакансіях.\n";
            return;
        }
        std::wcout << L"Актуальний список доступних вакансій:\n";
        for (auto& item : j) {
            std::wstring title = utf8ToWstring(item.value("title", ""));
            int total = item.value("total", 0);
            int free = item.value("free", 0);
            std::wcout << L"- " << title << L": усього " << total
                << L", вільно " << free << L"\n";
        }
    }
    catch (const std::exception& ex) {
        std::wcout << L"Помилка при читанні доступних вакансій: "
            << utf8ToWstring(ex.what()) << L"\n";
    }
}

void showAllVacancies() {
    try {
        std::vector<Vacancy> vacancies = loadVacancies(VACANCIES_FILE);
        if (vacancies.empty()) {
            std::wcout << L"Список вакансій порожній.\n";
            return;
        }
        std::wcout << L"Загальний список вакансій:\n";
        for (auto& v : vacancies) {
            std::wcout << L"- " << v.title << L" (усього місць: " << v.total << L")\n";
            std::wcout << L"  Опис: " << v.description << L"\n";
        }
    }
    catch (const std::exception& ex) {
        std::wcout << L"Помилка при читанні вакансій: "
            << utf8ToWstring(ex.what()) << L"\n";
    }
}

void clearScreen() {
    system("cls");
}

struct Calc {
    double a;
};

double opAdd(double a, double x) { return a + x; }
double opSub(double a, double x) { return a - x; }
double opMul(double a, double x) { return a * x; }

double opDiv(double a, double x) {
    if (x == 0.0) {
        throw std::runtime_error("Division by zero");
    }
    return a / x;
}

using Operation = double(*)(double, double);

void exe(Calc& c, double x, Operation op) {
    c.a = op(c.a, x);
}

void calcDemo() {
    try {
        Calc c;
        double x;
        std::wcout << L"Введіть початкове значення акумулятора a: ";
        if (!(std::wcin >> c.a)) {
            std::wcin.clear();
            std::wcin.ignore(std::numeric_limits<std::streamsize>::max(), L'\n');
            std::wcout << L"Некоректне введення.\n";
            return;
        }
        std::wcout << L"Введіть значення x: ";
        if (!(std::wcin >> x)) {
            std::wcin.clear();
            std::wcin.ignore(std::numeric_limits<std::streamsize>::max(), L'\n');
            std::wcout << L"Некоректне введення.\n";
            return;
        }
        std::wcin.ignore(std::numeric_limits<std::streamsize>::max(), L'\n');

        std::wcout << L"Оберіть операцію:\n";
        std::wcout << L"1. a = a + x\n";
        std::wcout << L"2. a = a - x\n";
        std::wcout << L"3. a = a * x\n";
        std::wcout << L"4. a = a / x\n";
        std::wcout << L"Ваш вибір: ";

        int opChoice;
        if (!(std::wcin >> opChoice)) {
            std::wcin.clear();
            std::wcin.ignore(std::numeric_limits<std::streamsize>::max(), L'\n');
            std::wcout << L"Некоректне введення.\n";
            return;
        }
        std::wcin.ignore(std::numeric_limits<std::streamsize>::max(), L'\n');

        Operation op = nullptr;
        if (opChoice == 1) op = opAdd;
        else if (opChoice == 2) op = opSub;
        else if (opChoice == 3) op = opMul;
        else if (opChoice == 4) op = opDiv;
        else {
            std::wcout << L"Некоректний вибір операції.\n";
            return;
        }

        exe(c, x, op);
        std::wcout << L"Результат у акумуляторі a: " << c.a << L"\n";
    }
    catch (const std::exception& ex) {
        std::wcout << L"Помилка калькулятора: "
            << utf8ToWstring(ex.what()) << L"\n";
    }
}

Employer employer;

int main() {
    _setmode(_fileno(stdout), _O_U16TEXT);
    _setmode(_fileno(stdin), _O_U16TEXT);

    if (!checkAllFilesExist()) {
        std::wcout << L"Помилка: не знайдені всі необхідні JSON-файли рядом з програмою.\n";
        std::wcout << L"Переконайтеся, що файли Employees.json, Employees_dissmissed.json, Vacancies.json та Available_vacancies.json знаходяться в одній папці з .exe.\n";
        std::wcout << L"\nНатисніть Enter для завершення...";
        pressEnter();
        return 1;
    }

    while (true) {
        clearScreen();
        std::wcout << L"Меню:\n";
        std::wcout << L"1. Прийняти працівника на роботу\n";
        std::wcout << L"2. Звільнити працівника з роботи\n";
        std::wcout << L"3. Переглянути актуальний список працевлаштованих людей\n";
        std::wcout << L"4. Переглянути список звільнених людей\n";
        std::wcout << L"5. Переглянути актуальний список доступних вакансій\n";
        std::wcout << L"6. Переглянути загальний список вакансій по компанії\n";
        std::wcout << L"7. Калькулятор\n";
        std::wcout << L"8. Вихід з програми\n";
        std::wcout << L"\nВаш вибір: ";

        int choice;
        if (!(std::wcin >> choice)) {
            std::wcin.clear();
            std::wcin.ignore(std::numeric_limits<std::streamsize>::max(), L'\n');
            std::wcout << L"Некоректне введення.\n";
            std::wcout << L"\nНатисніть Enter для продовження...";
            pressEnter();
            continue;
        }
        std::wcin.ignore(std::numeric_limits<std::streamsize>::max(), L'\n');

        clearScreen();

        if (choice == 1) {
            employer.hire();
        }
        else if (choice == 2) {
            employer.fireInteractive();
        }
        else if (choice == 3) {
            showEmployees();
        }
        else if (choice == 4) {
            showDismissed();
        }
        else if (choice == 5) {
            showAvailableVacancies();
        }
        else if (choice == 6) {
            showAllVacancies();
        }
        else if (choice == 7) {
            calcDemo();
        }
        else if (choice == 8) {
            std::wcout << L"Вихід з програми.\n";
            break;
        }
        else {
            std::wcout << L"Некоректний пункт меню.\n";
        }

        std::wcout << L"\nНатисніть Enter для повернення до меню...";
        pressEnter();
    }

    return 0;
}
