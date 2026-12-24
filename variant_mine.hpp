#pragma once
#include <string>
#include <sstream>
#include <iomanip>
#include <stdexcept>
#include <regex>

namespace TaskVariant {

    // 1. Структуры (по методичке)
    struct Input {
        double average_salary; // средний заработок
        int work_experience;   // трудовой стаж
        int period_days;         // период ( daily_budget)
        double marketing_spend;  // затраты ( daily_budget)

    };

    struct Output {
        std::string benefit_amount;   // размер пособия
        std::string payment_period;   // период выплаты
        std::string benefit_type;     // тип пособия
        std::string daily_budget; 
    };

    // 2. parse — разбор JSON-тела
    inline Input parse(const std::string& body) {
        Input in;
        auto get_val = [&](const std::string& key) -> std::string {
            std::regex re("\"" + key + "\"\\s*:\\s*\"?([^\",}]+)\"?");
            std::smatch match;
            if (std::regex_search(body, match, re)) return match[1];
            return "";
            };

        try {
            in.average_salary = std::stod(get_val("средний_заработок"));
            in.work_experience = std::stoi(get_val("трудовой_стаж"));
            in.period_days = std::stoi(get_val("period_days"));
            in.marketing_spend = std::stod(get_val("marketing_spend"));
        }
        catch (...) {
            in.average_salary = 0.0; in.work_experience = 0;
        }
        return in;
    }

    // 3. validate — проверка ограничений (по твоему заданию: от 0 до 500000 и от 0 до 50)
    inline void validate(const Input& in) {
        if (in.average_salary < 0 || in.average_salary > 500000) {
            throw std::runtime_error("{\"error\":\"средний_заработок должен быть от 0 до 500000 руб./мес.\"}");
        }
        if (in.work_experience < 0 || in.work_experience > 50) {
            throw std::runtime_error("{\"error\":\"трудовой_стаж должен быть от 0 до 50 лет\"}");
        }
    }
    // Вспомогательная функция: ставка пособия по номеру месяца (1..12)
    inline double monthly_rate(int month) {
        if (month >= 1 && month <= 3) return 0.75;
        if (month >= 4 && month <= 7) return 0.60;
        return 0.45;
    }

    // 4. calculate — расчет по формулам из твоего задания
    inline Output calculate(const Input& in) {
        Output out;
        double benefit = 0.0;

        // Логика расчета (базовая ставка 75% от среднего заработка)
        double rate = 0.75;
        benefit = in.average_salary * rate;

        // Ограничение максимумом 12700 и минимумом 1500
        if (benefit > 12700) benefit = 12700;
        if (benefit < 1500) benefit = 1500;

        // Определение периода выплаты (от стажа)
        int months = 6; // стандартный
        if (in.work_experience >= 5) months = 12; // по сокращению

        // Классификация типа
        std::string type = "стандартный";
        if (benefit == 12700) type = "по сокращению";
        if (benefit == 1500) type = "минимальный";

        // Формирование строк (как в примере вывода)
        std::ostringstream oss;
        oss << std::fixed << std::setprecision(0) << benefit;

        out.benefit_amount = "Пособие: " + oss.str() + " руб./мес.";
        out.payment_period = "Период выплаты: " + std::to_string(months) + " месяцев";
        out.benefit_type = "Тип: " + type;

        double daily = (in.period_days > 0) ? (in.marketing_spend / in.period_days) : 0.0;
        std::ostringstream oss2;
        oss2 << std::fixed << std::setprecision(2) << daily;
        out.daily_budget = "Дневной бюджет: " + oss2.str() + " руб.";

        return out;
    }

    // 5. to_json — формирование JSON-ответа
    inline std::string to_json(const Output& out) {
        return "{\"размер_пособия\":\"" + out.benefit_amount +
            "\", \"период_выплаты\":\"" + out.payment_period +
            "\", \"тип_пособия\":\"" + out.benefit_type +
            "\", \"daily_budget\":\"" + out.daily_budget + "\"}";
    }
}