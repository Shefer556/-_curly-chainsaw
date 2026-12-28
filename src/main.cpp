include <algorithm> 
#include <cmath> 
#include <fstream> 
#include <iomanip> 
#include <iostream> 
#include <limits> 
#include <map> 
#include <sstream> 
#include <stdexcept> 
#include <string> 
#include <vector> # 
 
struct StatResult { 
    std::size_t count = 0; 
    double sum = 0.0; 
    double minVal = 0.0; 
    double maxVal = 0.0; 
    double range = 0.0; 
    double mean = 0.0; 
    double median = 0.0; 
    std::vector<double> modes; 
    double populationVariance = 0.0; 
    double sampleVariance = 0.0; 
    double populationStdDev = 0.0; 
    double sampleStdDev = 0.0; 
    bool hasSampleVariance = false; 
}; 
 
class DataSet { 
private: 
    std::vector<double> data_; 
 
    static bool parseFiniteDouble(const std::string& token, double& value) { 
        std::istringstream stream(token); 
        stream >> value; 
        return stream && stream.peek() == std::char_traits<char>::eof() 
            && std::isfinite(value); 
    } 
 
public: 
    void addValue(double value) { 
        if (!std::isfinite(value)) { 
            throw std::invalid_argument("Допускаются только конечные числа."); 
        } 
        data_.push_back(value); 
    } 
 
    void clear() { data_.clear(); } 
    bool empty() const { return data_.empty(); } 
    std::size_t size() const { return data_.size(); } 
    const std::vector<double>& values() const { return data_; } 
 
    std::vector<double> getSorted() const { 
        std::vector<double> sorted = data_; 
        std::sort(sorted.begin(), sorted.end()); 
        return sorted; 
    } 
 
    std::size_t loadFromLine(const std::string& line) { 
        std::istringstream input(line); 
        std::string token; 
        std::size_t loaded = 0; 
        while (input >> token) { 
            double value = 0.0; 
            if (parseFiniteDouble(token, value)) { 
                data_.push_back(value); 
                ++loaded; 
            } 
        } 
        return loaded; 
    } 
 
    std::size_t loadFromFile(const std::string& filename) { 
        std::ifstream file(filename); 
        if (!file.is_open()) { 
            throw std::runtime_error("Не удалось открыть файл: " + filename); 
        } 
 
        std::size_t loaded = 0; 
        std::string token; 
        while (file >> token) { 
            double value = 0.0; 
            if (parseFiniteDouble(token, value)) { 
                data_.push_back(value); 
                ++loaded; 
            } 
        } 
        if (file.bad()) { 
            throw std::runtime_error("Ошибка чтения файла: " + filename); 
        } 
        return loaded; 
    } 
}; 
 
class StatisticsCalculator { 
public: 
    static StatResult calculate(const DataSet& dataSet) { 
        if (dataSet.empty()) { 
            throw std::invalid_argument("Выборка пуста. Добавьте хотя бы одно число."); 
        } 
 
        const auto& vals = dataSet.values(); 
        StatResult res; 
        res.count = vals.size(); 
        res.minVal = vals.front(); 
        res.maxVal = vals.front(); 
 
        std::map<double, std::size_t> freq; 
        for (double x : vals) { 
            res.sum += x; 
            if (!std::isfinite(res.sum)) { 
                throw std::overflow_error("Переполнение при вычислении суммы."); 
            } 
            res.minVal = std::min(res.minVal, x); 
            res.maxVal = std::max(res.maxVal, x); 
            // Для учебной задачи частоты сравниваются с точностью 1e-9. 
            const double rounded = std::round(x * 1e9) / 1e9; 
            ++freq[rounded]; 
        } 
 
        res.range = res.maxVal - res.minVal; 
        res.mean = res.sum / static_cast<double>(res.count); 
 
        const std::vector<double> sorted = dataSet.getSorted(); 
        if (res.count % 2 == 1) { 
            res.median = sorted[res.count / 2]; 
        } else { 
            res.median = sorted[res.count / 2 - 1] / 2.0 
                       + sorted[res.count / 2] / 2.0; 
        } 
 
        std::size_t maxFreq = 0; 
        for (const auto& item : freq) { 
            maxFreq = std::max(maxFreq, item.second); 
        } 
        if (maxFreq > 1) { 
            for (const auto& item : freq) { 
                if (item.second == maxFreq) { 
                    res.modes.push_back(item.first); 
                } 
            } 
        } 
 
        double squaredDeviationSum = 0.0; 
        for (double x : vals) { 
            const double difference = x - res.mean; 
            squaredDeviationSum += difference * difference; 
        } 
 
        res.populationVariance = squaredDeviationSum / static_cast<double>(res.count); 
        res.populationStdDev = std::sqrt(res.populationVariance); 
 
        if (res.count > 1) { 
            res.hasSampleVariance = true; 
            res.sampleVariance = squaredDeviationSum / static_cast<double>(res.count - 1); 
            res.sampleStdDev = std::sqrt(res.sampleVariance); 
        } 
        return res; 
    } 
}; 
 
class ReportExporter { 
public: 
    static std::string formatReport(const StatResult& res) { 
        std::ostringstream out; 
        out << std::fixed << std::setprecision(4); 
        out << "=== СТАТИСТИЧЕСКАЯ СВОДКА ===\n"; 
        out << "Количество элементов (n): " << res.count << "\n"; 
        out << "Сумма элементов: " << res.sum << "\n"; 
        out << "Минимум: " << res.minVal << "\n"; 
        out << "Максимум: " << res.maxVal << "\n"; 
        out << "Размах: " << res.range << "\n"; 
        out << "Среднее арифметическое: " << res.mean << "\n"; 
        out << "Медиана: " << res.median << "\n"; 
        out << "Мода: "; 
        if (res.modes.empty()) { 
            out << "отсутствует\n"; 
        } else { 
            for (std::size_t i = 0; i < res.modes.size(); ++i) { 
                if (i > 0) out << ", "; 
                out << res.modes[i]; 
            } 
            out << "\n"; 
        } 
        out << "Генеральная дисперсия: " << res.populationVariance << "\n"; 
        out << "Генеральное стандартное отклонение: " << res.populationStdDev << "\n"; 
        if (res.hasSampleVariance) { 
            out << "Выборочная дисперсия: " << res.sampleVariance << "\n"; 
            out << "Выборочное стандартное отклонение: " << res.sampleStdDev << "\n"; 
        } else { 
            out << "Выборочная дисперсия: не определена (n < 2)\n"; 
        } 
        return out.str(); 
    } 
 
    static void saveToFile(const StatResult& res, const std::string& filename) { 
        std::ofstream file(filename); 
        if (!file.is_open()) { 
            throw std::runtime_error("Не удалось сохранить отчёт в файл: " + filename); 
        } 
        file << formatReport(res); 
        if (!file) { 
            throw std::runtime_error("Ошибка записи отчёта в файл: " + filename); 
        } 
    } 
}; 
 
void showMenu() { 
    std::cout << "\n--- Анализатор статистических характеристик ---\n" 
              << "1. Ввести числа вручную (через пробел)\n" 
              << "2. Загрузить числа из текстового файла\n" 
              << "3. Показать статистическую сводку\n" 
              << "4. Сохранить отчёт в файл\n" 
              << "5. Очистить текущую выборку\n" 
              << "0. Выход\n" 
              << "Выберите пункт меню: "; 
} 
 
int main() { 
    DataSet dataSet; 
    int choice = -1; 
 
    while (choice != 0) { 
        showMenu(); 
        if (!(std::cin >> choice)) { 
            std::cin.clear(); 
            std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n'); 
            std::cout << "Ошибка: введите номер пункта меню.\n"; 
            continue; 
        } 
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n'); 
 
        try { 
            if (choice == 1) { 
                std::cout << "Введите числа через пробел: "; 
                std::string line; 
                std::getline(std::cin, line); 
                const std::size_t added = dataSet.loadFromLine(line); 
                std::cout << "Добавлено корректных чисел: " << added 
                          << " (всего: " << dataSet.size() << ")\n"; 
            } else if (choice == 2) { 
                std::cout << "Введите путь к файлу: "; 
                std::string path; 
                std::getline(std::cin, path); 
                const std::size_t added = dataSet.loadFromFile(path); 
                std::cout << "Загружено корректных чисел: " << added 
                          << " (всего: " << dataSet.size() << ")\n"; 
            } else if (choice == 3) { 
                const StatResult result = StatisticsCalculator::calculate(dataSet); 
                std::cout << "\n" << ReportExporter::formatReport(result); 
            } else if (choice == 4) { 
                const StatResult result = StatisticsCalculator::calculate(dataSet); 
                std::cout << "Имя файла для сохранения (например, report.txt): "; 
                std::string path; 
                std::getline(std::cin, path); 
                ReportExporter::saveToFile(result, path); 
                std::cout << "Отчёт успешно сохранён.\n"; 
            } else if (choice == 5) { 
                dataSet.clear(); 
                std::cout << "Выборка очищена.\n"; 
            } else if (choice == 0) { 
                std::cout << "Завершение работы программы.\n"; 
            } else { 
                std::cout << "Неизвестный пункт меню.\n"; 
            } 
        } catch (const std::exception& ex) { 
            std::cout << "Ошибка: " << ex.what() << "\n"; 
        } 
    } 
    return 0; 
} 

 