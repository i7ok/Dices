#include <iostream>
#include <random>
#include <vector>
#include <string>
#include <sstream>
#include <map>
#include <algorithm>
#include <cmath>
#include <iomanip>
#include <limits> 
#include <locale> 


std::mt19937 rng(std::random_device{}());


struct DiceComponent {
    int number_of_dices = 0;
    int number_of_edges = 0;
    int modifier = 0;
};

struct DiceSet {
    std::vector<DiceComponent> components;
};

int roll_single_dice(int number_of_edges) {
    if (number_of_edges < 1) return 0;
    std::uniform_int_distribution<int> dist(1, number_of_edges);
    return dist(rng);
}


int dice(const DiceSet& spec) {
    int total_result = 0;
    for (const auto& component : spec.components) {
        for (int i = 0; i < component.number_of_dices; ++i) {
            total_result += roll_single_dice(component.number_of_edges);
        }
        total_result += component.modifier;
    }
    return total_result;
}

DiceSet parse_dice_string(const std::string& spec_str) {
    DiceSet spec;
    std::string clean_str = spec_str;
    clean_str.erase(std::remove(clean_str.begin(), clean_str.end(), ' '), clean_str.end());

    std::stringstream ss_segments(clean_str);
    std::string segment;

    while (std::getline(ss_segments, segment, ',')) {
        if (segment.empty()) continue;
        if (segment[0] != '+' && segment[0] != '-') {
            segment = "+" + segment;
        }

        size_t current_pos = 0;
        while (current_pos < segment.length()) {
            char sign = segment[current_pos];
            current_pos++;
            if (current_pos >= segment.length()) break;

            size_t next_op_plus = segment.find('+', current_pos);
            size_t next_op_minus = segment.find('-', current_pos);

            size_t end_pos = segment.length();
            if (next_op_plus != std::string::npos) end_pos = std::min(end_pos, next_op_plus);
            if (next_op_minus != std::string::npos) end_pos = std::min(end_pos, next_op_minus);

            std::string part = segment.substr(current_pos, end_pos - current_pos);
            current_pos = end_pos;

            if (part.empty()) continue;

            DiceComponent comp;
            bool is_die_part = (part.find('d') != std::string::npos);

            if (is_die_part) {
                size_t d_pos = part.find('d');
                std::string count_str = part.substr(0, d_pos);
                std::string sides_str = part.substr(d_pos + 1);

                try {
                    comp.number_of_dices = count_str.empty() ? 1 : std::stoi(count_str);
                    comp.number_of_edges = std::stoi(sides_str);
                }
                catch (...) { continue; }
            }
            else {
                try {
                    comp.modifier = std::stoi(part);
                }
                catch (...) { continue; }
            }

            if (sign == '-') {
                if (!is_die_part) {
                    comp.modifier = -comp.modifier;
                }
            }

            if (comp.number_of_edges > 0 || (!is_die_part && comp.modifier != 0)) {
                spec.components.push_back(comp);
            }
        }
    }
    return spec;
}


void analyze_distribution(const std::string& dice_spec, int num_trials) {

    std::string clean_str = dice_spec;
    clean_str.erase(std::remove(clean_str.begin(), clean_str.end(), ' '), clean_str.end());

    std::stringstream ss_specs(clean_str);
    std::string individual_spec;

    while (std::getline(ss_specs, individual_spec, ',')) {

        if (individual_spec.empty()) continue;

        DiceSet spec = parse_dice_string(individual_spec);

        std::cout << "\n==========================================================\n";
        std::cout << "АНАЛИЗ ДЛЯ БЛОКА: " << individual_spec << "\n";
        std::cout << "Количество испытаний (N): " << num_trials << "\n";

        std::map<int, int> frequency_map;

        for (int i = 0; i < num_trials; ++i) {
            int result = dice(spec); 
            frequency_map[result]++;
        }

        std::cout << "\nРезультат | Количество | Частота (%)\n";
        std::cout << "------------------------------------------\n";

        for (const auto& pair : frequency_map) {
            int result = pair.first;
            int count = pair.second;
            double percentage = (static_cast<double>(count) / num_trials) * 100.0;

            std::cout << std::setw(9) << result << " | "
                << std::setw(10) << count << " | "
                << std::fixed << std::setprecision(2) << std::setw(10) << percentage << "%\n";
        }
        std::cout << "------------------------------------------\n";
    }
}

int get_valid_trials() {
    int trials = 0;
    while (trials <= 0) {
        std::cout << "Введите желаемое количество испытаний (N) для симуляции (рекомендуется >10000): ";
        if (!(std::cin >> trials) || trials <= 0) {
            std::cerr << "Некорректный ввод. Пожалуйста, введите положительное целое число.\n";
            std::cin.clear();
            std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        }
        else {
            return trials;
        }
    }
    return 0;
}


std::string display_parsed_structure(const std::string& spec_str) {
    DiceSet spec = parse_dice_string(spec_str);
    std::stringstream ss;

    ss << "--- СИСТЕМА ПОНЯЛА ВВОД КАК ---\n";
    ss << "Исходная строка: \"" << spec_str << "\"\n";
    ss << "Всего атомарных элементов: " << spec.components.size() << "\n";

    for (size_t i = 0; i < spec.components.size(); ++i) {
        const auto& comp = spec.components[i];
        ss << "Элемент " << i + 1 << ": ";

        if (comp.number_of_edges > 0) {
            ss << comp.number_of_dices << "d" << comp.number_of_edges;
        }

        if (comp.modifier != 0) {
            ss << (comp.modifier > 0 ? " + " : " - ") << std::abs(comp.modifier);
        }

        if (comp.number_of_edges == 0 && comp.modifier != 0) {
            ss << " (Чистый модификатор)";
        }
        ss << "\n";
    }
    return ss.str();
}


int main() {

    std::setlocale(LC_ALL, "Russian");

    int trials_input = get_valid_trials();

    std::cout << "\n--- СИСТЕМА БРОСКОВ КУБИКОВ АКТИВИРОВАНА ---\n";
    std::cout << "Текущее количество испытаний для анализа: " << trials_input << "\n";

    std::string user_input;
    std::cout << "\nВведите спецификацию броска (например, '2d6+2,3d10-1'): ";

    std::getline(std::cin >> std::ws, user_input);

    if (user_input.empty()) {
        std::cout << "Ввод пуст. Завершение программы.\n";
        return 0;
    }

    std::cout << display_parsed_structure(user_input) << "\n";

    DiceSet setup = parse_dice_string(user_input);
    int roll_result = dice(setup);

    std::cout << "ПРЯМОЙ БРОСОК (Суммирующий результат): " << roll_result << "\n";

    std::cout << "\n--- АНАЛИЗ РАСПРЕДЕЛЕНИЙ ---\n";
    analyze_distribution(user_input, trials_input);

    std::cout << "\nПрограмма завершена. Нажмите Enter для выхода.\n";
    std::cin.get();
    return 0;
}