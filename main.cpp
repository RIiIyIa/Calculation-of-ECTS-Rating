#include <iostream>
#include <iomanip>
#include <string>
#include <limits>
#include <chrono>
#include <algorithm>
#include <vector>
#include <cmath>
#include <random>

#ifdef _WIN32
#include <windows.h>
#endif

// Структура для опису навчальної дисципліни
struct Discipline {
    std::string title;
    double credits;
    int score100;
    std::string gradeECTS;
};

// Структура для опису здобувача вищої освіти
struct Student {
    int id;
    std::string fullName;
    Discipline* subjects; // Вказівник на динамічний масив дисциплін
    int subjectCount;
    double simpleAverage;
    double weightedAverage;
    std::string overallECTS;
};

// Конвертація 100-бальної оцінки у шкалу ECTS
std::string convertToECTS(double score) {
    if (score >= 90.0) return "A";
    if (score >= 82.0) return "B";
    if (score >= 75.0) return "C";
    if (score >= 64.0) return "D";
    if (score >= 60.0) return "E";
    if (score >= 35.0) return "FX";
    return "F";
}

// Розрахунок простого середнього, середньозваженого рейтингового балу та оцінки ECTS
void calculateStudentRating(Student& st) {
    double totalRawScore = 0.0;
    double totalWeightedScore = 0.0;
    double totalCredits = 0.0;

    for (int i = 0; i < st.subjectCount; ++i) {
        st.subjects[i].gradeECTS = convertToECTS(st.subjects[i].score100);
        totalRawScore += st.subjects[i].score100;
        totalWeightedScore += st.subjects[i].score100 * st.subjects[i].credits;
        totalCredits += st.subjects[i].credits;
    }

    st.simpleAverage = (st.subjectCount > 0) ? (totalRawScore / st.subjectCount) : 0.0;
    st.weightedAverage = (totalCredits > 0.0) ? (totalWeightedScore / totalCredits) : 0.0;
    // Порівняння відбувається за точним не округленим значенням weightedAverage
    st.overallECTS = convertToECTS(st.weightedAverage);
}

// Перевірка наявності студента з вказаним ID
bool isStudentIdExists(const Student* group, int size, int id) {
    for (int i = 0; i < size; ++i) {
        if (group[i].id == id) return true;
    }
    return false;
}

// Динамічне додавання студента з геометричним зростанням ємності (capacity * 2)
void addStudentToGroup(Student*& group, int& size, int& capacity, const Student& newStudent) {
    if (size >= capacity) {
        int newCapacity = (capacity == 0) ? 4 : capacity * 2;
        Student* newGroup = new Student[newCapacity];
        for (int i = 0; i < size; ++i) {
            newGroup[i] = group[i]; // Поверхневе копіювання разом із вказівником subjects
        }
        delete[] group; // Звільняється лише масив структур, вкладені масиви дисциплін залишаються валідними
        group = newGroup;
        capacity = newCapacity;
    }
    group[size] = newStudent;
    size++;
}

// Альтернативна реалізація додавання зі збільшенням розміру на +1 (для порівняння)
void addStudentLinear(Student*& group, int& size, const Student& newStudent) {
    Student* newGroup = new Student[size + 1];
    for (int i = 0; i < size; ++i) {
        newGroup[i] = group[i];
    }
    newGroup[size] = newStudent;
    delete[] group;
    group = newGroup;
    size++;
}

// Динамічне видалення студента з масиву групи за ID
bool removeStudentById(Student*& group, int& size, int targetId) {
    int idx = -1;
    for (int i = 0; i < size; ++i) {
        if (group[i].id == targetId) {
            idx = i;
            break;
        }
    }
    if (idx == -1) return false;

    delete[] group[idx].subjects; // Звільняємо вкладений масив дисциплін видаленого студента

    for (int i = idx; i < size - 1; ++i) {
        group[i] = group[i + 1];
    }
    size--;
    return true;
}

// Сортування масиву студентів за спаданням рейтингового балу (Selection Sort)
void sortGroupByRating(Student* group, int size) {
    for (int i = 0; i < size - 1; ++i) {
        int maxIdx = i;
        for (int j = i + 1; j < size; ++j) {
            if (group[j].weightedAverage > group[maxIdx].weightedAverage) {
                maxIdx = j;
            }
        }
        if (maxIdx != i) {
            Student temp = group[i];
            group[i] = group[maxIdx];
            group[maxIdx] = temp;
        }
    }
}

// Альтернативний алгоритм: сортування вставками (Insertion Sort)
void insertionSortByRating(Student* group, int size) {
    for (int i = 1; i < size; ++i) {
        Student key = group[i];
        int j = i - 1;
        while (j >= 0 && group[j].weightedAverage < key.weightedAverage) {
            group[j + 1] = group[j];
            j--;
        }
        group[j + 1] = key;
    }
}

// Допоміжна функція для вирівнювання рядків із кирилицею (UTF-8)
std::string padRightUTF8(const std::string& text, size_t width) {
    size_t charCount = 0;
    for (unsigned char c : text) {
        if ((c & 0xC0) != 0x80) {
            charCount++;
        }
    }
    if (charCount >= width) {
        return text + " ";
    }
    return text + std::string(width - charCount, ' ');
}

// Безпечне зчитування цілого числа із захистом від зациклення потоку
int readIntSafe(const std::string& prompt) {
    int value;
    while (true) {
        std::cout << prompt;
        if (std::cin >> value) {
            std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
            return value;
        }
        std::cout << "Помилка введення: очікується ціле число. Спробуйте ще раз.\n";
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
    }
}

// Безпечне зчитування дійсного числа із захистом від зациклення потоку
double readDoubleSafe(const std::string& prompt) {
    double value;
    while (true) {
        std::cout << prompt;
        if (std::cin >> value) {
            std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
            return value;
        }
        std::cout << "Помилка введення: очікується числове значення. Спробуйте ще раз.\n";
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
    }
}

// Виведення рейтингової таблиці академічної групи
void printRatingTable(const Student* group, int size) {
    if (size == 0) {
        std::cout << "\nСписок академічної групи порожній.\n";
        return;
    }
    std::cout << "\n=================================================================================\n";
    std::cout << padRightUTF8("Місце", 8)
              << padRightUTF8("ID", 6)
              << padRightUTF8("ПІБ здобувача", 24)
              << padRightUTF8("Сер. бал", 12)
              << padRightUTF8("Рейтинг (100)", 18)
              << "Оцінка ECTS\n";
    std::cout << "---------------------------------------------------------------------------------\n";
    for (int i = 0; i < size; ++i) {
        std::cout << padRightUTF8(std::to_string(i + 1), 8)
                  << padRightUTF8(std::to_string(group[i].id), 6)
                  << padRightUTF8(group[i].fullName, 24)
                  << std::left << std::setw(12) << std::fixed << std::setprecision(2) << group[i].simpleAverage
                  << std::left << std::setw(18) << std::fixed << std::setprecision(2) << group[i].weightedAverage
                  << group[i].overallECTS << "\n";
    }
    std::cout << "=================================================================================\n";
}

// Детальний перегляд оцінок конкретного студента
void printStudentDetails(const Student* group, int size, int targetId) {
    for (int i = 0; i < size; ++i) {
        if (group[i].id == targetId) {
            std::cout << "\nЗдобувач: " << group[i].fullName << " (ID: " << group[i].id << ")\n";
            for (int j = 0; j < group[i].subjectCount; ++j) {
                std::cout << "  - " << group[i].subjects[j].title
                          << " (" << group[i].subjects[j].credits << " кр.): "
                          << group[i].subjects[j].score100 << " балів ["
                          << group[i].subjects[j].gradeECTS << "]\n";
            }
            std::cout << "Просте середнє: " << std::fixed << std::setprecision(2) << group[i].simpleAverage
                      << " | Підсумковий рейтинг: " << std::fixed << std::setprecision(4)
                      << group[i].weightedAverage << " (вивід: " << std::setprecision(2)
                      << group[i].weightedAverage << ", ECTS: " << group[i].overallECTS << ")\n";
            return;
        }
    }
    std::cout << "Здобувача з вказаним ID не знайдено.\n";
}

// Повне звільнення всієї виділеної динамічної пам'яті
void freeGroupMemory(Student*& group, int& size, int& capacity) {
    for (int i = 0; i < size; ++i) {
        delete[] group[i].subjects;
        group[i].subjects = nullptr;
    }
    delete[] group;
    group = nullptr;
    size = 0;
    capacity = 0;
}

// Допоміжна функція створення тестового запису
Student createSampleStudent(int id, const std::string& name, int s1, int s2, int s3, int s4) {
    Student st;
    st.id = id;
    st.fullName = name;
    st.subjectCount = 4;
    st.subjects = new Discipline[st.subjectCount];
    st.subjects[0] = {"Алгоритми та структури даних", 5.0, s1, ""};
    st.subjects[1] = {"Об'єктно-орієнтоване програмування", 4.5, s2, ""};
    st.subjects[2] = {"Вища математика", 4.0, s3, ""};
    st.subjects[3] = {"Філософія", 3.0, s4, ""};
    calculateStudentRating(st);
    return st;
}

// Інтерактивне введення даних нового студента з перевіркою унікальності ID
Student inputStudentFromConsole(const Student* group, int size) {
    Student st;
    while (true) {
        st.id = readIntSafe("Введіть унікальний ID здобувача (> 0): ");
        if (st.id <= 0) {
            std::cout << "Помилка: ID має бути додатним цілим числом!\n";
        } else if (isStudentIdExists(group, size, st.id)) {
            std::cout << "Помилка: здобувач з ID = " << st.id << " вже існує у групі!\n";
        } else {
            break;
        }
    }

    std::cout << "Введіть ПІБ здобувача: ";
    std::getline(std::cin, st.fullName);

    while (true) {
        st.subjectCount = readIntSafe("Введіть кількість дисциплін (> 0): ");
        if (st.subjectCount > 0) break;
        std::cout << "Помилка: кількість дисциплін має бути більшою за 0!\n";
    }

    st.subjects = new Discipline[st.subjectCount];
    for (int i = 0; i < st.subjectCount; ++i) {
        std::cout << "Дисципліна #" << (i + 1) << " - назва: ";
        std::getline(std::cin, st.subjects[i].title);

        while (true) {
            st.subjects[i].credits = readDoubleSafe("Кількість кредитів ECTS (> 0): ");
            if (st.subjects[i].credits > 0.0) break;
            std::cout << "Помилка: кількість кредитів має бути більшою за 0!\n";
        }

        while (true) {
            st.subjects[i].score100 = readIntSafe("Оцінка за 100-бальною шкалою (0-100): ");
            if (st.subjects[i].score100 >= 0 && st.subjects[i].score100 <= 100) break;
            std::cout << "Помилка: оцінка має бути в межах від 0 до 100!\n";
        }
    }

    calculateStudentRating(st);
    return st;
}

// Експериментальне дослідження продуктивності (режим бенчмарку з <chrono>)
void runPerformanceBenchmark() {
    int sizes[] = {100, 1000, 10000, 50000};
    std::mt19937 rng(42);
    std::uniform_int_distribution<int> dist(50, 100);

    std::cout << "\n=== ЕКСПЕРИМЕНТАЛЬНИЙ ЗАМІР ПРОДУКТИВНОСТІ (<chrono>) ===\n";
    std::cout << "N\tAdd(+1) мс\tAdd(x2) мс\tSelection мс\tInsertion мс\tstd::sort мс\n";

    for (int n : sizes) {
        Student* arrLin = nullptr;
        int szLin = 0;
        auto t1 = std::chrono::high_resolution_clock::now();
        for (int i = 0; i < n; ++i) {
            Student s;
            s.id = i + 1;
            s.fullName = "Student_" + std::to_string(i + 1);
            s.subjectCount = 0;
            s.subjects = nullptr;
            s.simpleAverage = dist(rng);
            s.weightedAverage = s.simpleAverage + (i % 100) * 0.005;
            s.overallECTS = convertToECTS(s.weightedAverage);
            addStudentLinear(arrLin, szLin, s);
        }
        auto t2 = std::chrono::high_resolution_clock::now();
        double msAddLin = std::chrono::duration<double, std::milli>(t2 - t1).count();

        Student* arrGeom = nullptr;
        int szGeom = 0, capGeom = 0;
        auto t3 = std::chrono::high_resolution_clock::now();
        for (int i = 0; i < n; ++i) {
            addStudentToGroup(arrGeom, szGeom, capGeom, arrLin[i]);
        }
        auto t4 = std::chrono::high_resolution_clock::now();
        double msAddGeom = std::chrono::duration<double, std::milli>(t4 - t3).count();

        Student* arrSel = new Student[n];
        Student* arrIns = new Student[n];
        Student* arrStd = new Student[n];
        for (int i = 0; i < n; ++i) {
            arrSel[i] = arrLin[i];
            arrIns[i] = arrLin[i];
            arrStd[i] = arrLin[i];
        }

        auto t5 = std::chrono::high_resolution_clock::now();
        sortGroupByRating(arrSel, n);
        auto t6 = std::chrono::high_resolution_clock::now();
        double msSel = std::chrono::duration<double, std::milli>(t6 - t5).count();

        auto t7 = std::chrono::high_resolution_clock::now();
        insertionSortByRating(arrIns, n);
        auto t8 = std::chrono::high_resolution_clock::now();
        double msIns = std::chrono::duration<double, std::milli>(t8 - t7).count();

        auto t9 = std::chrono::high_resolution_clock::now();
        std::sort(arrStd, arrStd + n, [](const Student& a, const Student& b) {
            return a.weightedAverage > b.weightedAverage;
        });
        auto t10 = std::chrono::high_resolution_clock::now();
        double msStd = std::chrono::duration<double, std::milli>(t10 - t9).count();

        std::cout << n << "\t"
                  << std::fixed << std::setprecision(3) << msAddLin << "\t\t"
                  << msAddGeom << "\t\t"
                  << msSel << "\t\t"
                  << msIns << "\t\t"
                  << msStd << "\n";

        delete[] arrLin;
        delete[] arrGeom;
        delete[] arrSel;
        delete[] arrIns;
        delete[] arrStd;
    }
}

int main(int argc, char* argv[]) {
#ifdef _WIN32
    SetConsoleCP(65001);
    SetConsoleOutputCP(65001);
#endif

    if (argc > 1 && std::string(argv[1]) == "--bench") {
        runPerformanceBenchmark();
        return 0;
    }

    Student* group = nullptr;
    int groupSize = 0;
    int groupCapacity = 0;
    int choice = -1;

    while (choice != 0) {
        std::cout << "\n--- СИСТЕМА РОЗРАХУНКУ РЕЙТИНГУ АКАДЕМІЧНОЇ ГРУПИ ---\n"
                  << "1. Завантажити демонстраційні дані групи\n"
                  << "2. Додати нового здобувача\n"
                  << "3. Видалити здобувача за ID\n"
                  << "4. Розрахувати та вивести рейтинговий список\n"
                  << "5. Переглянути деталізацію оцінок здобувача\n"
                  << "6. Запустити експериментальний бенчмарк (<chrono>)\n"
                  << "0. Вихід із програми\n";
        choice = readIntSafe("Ваш вибір: ");

        if (choice == 1) {
            freeGroupMemory(group, groupSize, groupCapacity);
            addStudentToGroup(group, groupSize, groupCapacity, createSampleStudent(1, "Ткаченко М. А.", 74, 70, 68, 75));
            addStudentToGroup(group, groupSize, groupCapacity, createSampleStudent(2, "Ковальчук О. В.", 96, 94, 90, 88));
            addStudentToGroup(group, groupSize, groupCapacity, createSampleStudent(3, "Кравчук А. І.", 55, 58, 60, 62));
            addStudentToGroup(group, groupSize, groupCapacity, createSampleStudent(4, "Мельник Д. Л.", 90, 85, 80, 76));
            addStudentToGroup(group, groupSize, groupCapacity, createSampleStudent(5, "Савченко В. П.", 60, 62, 61, 65));
            addStudentToGroup(group, groupSize, groupCapacity, createSampleStudent(6, "Бондаренко І. С.", 75, 80, 85, 92));
            std::cout << "Демонстраційні дані (6 здобувачів) завантажено.\n";
        } else if (choice == 2) {
            addStudentToGroup(group, groupSize, groupCapacity, inputStudentFromConsole(group, groupSize));
            std::cout << "Здобувача успішно додано до динамічного масиву (розмір: "
                      << groupSize << ", ємність: " << groupCapacity << ").\n";
        } else if (choice == 3) {
            int id = readIntSafe("Введіть ID здобувача для видалення: ");
            if (removeStudentById(group, groupSize, id)) {
                std::cout << "Запис видалено. Поточний розмір масиву: " << groupSize << ".\n";
            } else {
                std::cout << "Здобувача з таким ID не знайдено.\n";
            }
        } else if (choice == 4) {
            sortGroupByRating(group, groupSize);
            printRatingTable(group, groupSize);
        } else if (choice == 5) {
            int id = readIntSafe("Введіть ID здобувача: ");
            printStudentDetails(group, groupSize, id);
        } else if (choice == 6) {
            runPerformanceBenchmark();
        } else if (choice != 0) {
            std::cout << "Невідомий пункт меню. Оберіть значення від 0 до 6.\n";
        }
    }

    freeGroupMemory(group, groupSize, groupCapacity);
    return 0;
}
