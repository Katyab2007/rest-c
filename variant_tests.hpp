#pragma once
#include "variant_mine.hpp"
#include <vector>
#include <string>

namespace VariantTests {

    struct TestResult {
        int id;
        std::string name;
        bool passed;
    };

    inline std::vector<TestResult> run_all() {
        using namespace TaskVariant;
        std::vector<TestResult> results;
        int id = 1;

        auto check = [&](const std::string& name, bool ok) {
            results.push_back({ id++, name, ok });
            };

        // 1. Контрольный пример: 30000, 3 -> 12700
        {
            Input in{ 30000, 3 };
            auto out = calculate(in);
            check("Контрольный пример 30000/3", out.benefit_amount.find("12700") != std::string::npos);
        }

        // 2. 10000, 2 -> 7500 (75%)
        {
            Input in{ 10000, 2 };
            auto out = calculate(in);
            check("75% от 10000 = 7500", out.benefit_amount.find("7500") != std::string::npos);
        }

        // 3. 2000, 1 -> 1500 (минимум)
        {
            Input in{ 2000, 1 };
            auto out = calculate(in);
            check("Минимум 1500", out.benefit_amount.find("1500") != std::string::npos);
        }

        // 4. 5000, 0 -> 3750
        {
            Input in{ 5000, 0 };
            auto out = calculate(in);
            check("75% от 5000 = 3750", out.benefit_amount.find("3750") != std::string::npos);
        }

        // 5. 15000, 5 -> 11250, 12 мес.
        {
            Input in{ 15000, 5 };
            auto out = calculate(in);
            check("Стаж 5 -> 12 мес.", out.payment_period.find("12") != std::string::npos);
        }

        // 6. 40000, 10 -> 12700 (макс)
        {
            Input in{ 40000, 10 };
            auto out = calculate(in);
            check("Максимум 12700", out.benefit_amount.find("12700") != std::string::npos);
        }

        // 7. 20000, 4 -> 12700 (75% = 15000 -> макс)
        {
            Input in{ 20000, 4 };
            auto out = calculate(in);
            check("Ограничение максимума 12700", out.benefit_amount.find("12700") != std::string::npos);
        }

        // 8. 8000, 6 -> 6000
        {
            Input in{ 8000, 6 };
            auto out = calculate(in);
            check("75% от 8000 = 6000", out.benefit_amount.find("6000") != std::string::npos);
        }

        // 9. Граница мин: 0, 0 -> 1500
        {
            Input in{ 0, 0 };
            auto out = calculate(in);
            check("Граница минимум 0/0 -> 1500", out.benefit_amount.find("1500") != std::string::npos);
        }

        // 10. Граница макс: 500000, 50 -> 12700
        {
            Input in{ 500000, 50 };
            auto out = calculate(in);
            check("Граница максимум 500000/50 -> 12700", out.benefit_amount.find("12700") != std::string::npos);
        }

        // 11. 500000, 0 -> 12700, 6 мес.
        {
            Input in{ 500000, 0 };
            auto out = calculate(in);
            check("500000/0 -> 12700", out.benefit_amount.find("12700") != std::string::npos);
        }

        // 12. 0, 50 -> 1500, 12 мес.
        {
            Input in{ 0, 50 };
            auto out = calculate(in);
            check("0/50 -> 1500", out.benefit_amount.find("1500") != std::string::npos);
        }

        // 13. Невалидные: -100, 3 -> validate бросает исключение
        {
            Input in{ -100, 3 };
            bool thrown = false;
            try { validate(in); }
            catch (...) { thrown = true; }
            check("Невалидный заработок -100", thrown);
        }

        // 14. 600000, 3 -> validate бросает
        {
            Input in{ 600000, 3 };
            bool thrown = false;
            try { validate(in); }
            catch (...) { thrown = true; }
            check("Заработок > 500000", thrown);
        }

        // 15. 30000, -1 -> validate бросает
        {
            Input in{ 30000, -1 };
            bool thrown = false;
            try { validate(in); }
            catch (...) { thrown = true; }
            check("Стаж < 0", thrown);
        }

        // 16. 30000, 60 -> validate бросает
        {
            Input in{ 30000, 60 };
            bool thrown = false;
            try { validate(in); }
            catch (...) { thrown = true; }
            check("Стаж > 50", thrown);
        }

        // 17. Нечисловое значение -> parse возвращает 0
        {
            auto in = parse("{\"средний_заработок\":\"abc\",\"трудовой_стаж\":3}");
            check("Нечисловой заработок -> 0", in.average_salary == 0.0);
        }

        // 18. parse корректного JSON
        {
            auto in = parse("{\"средний_заработок\":30000,\"трудовой_стаж\":3}");
            check("parse корректного JSON", in.average_salary == 30000.0 && in.work_experience == 3);
        }

        // 19. to_json содержит все три поля
        {
            Input in{ 30000, 3 };
            auto out = calculate(in);
            auto json = to_json(out);
            check("to_json содержит поля", json.find("размер_пособия") != std::string::npos &&
                json.find("период_выплаты") != std::string::npos &&
                json.find("тип_пособия") != std::string::npos);
        }

        // 20. Тип пособия для минимума — «минимальный»
        {
            Input in{ 2000, 1 };
            auto out = calculate(in);
            check("Тип минимальный", out.benefit_type.find("минимальный") != std::string::npos);
        }
        // 21. Ставка 1-го месяца — 75%
        {
            check("monthly_rate(1) = 0.75", monthly_rate(1) == 0.75);
        }

        // 22. Ставка 3-го месяца — 75% (граница)
        {
            check("monthly_rate(3) = 0.75", monthly_rate(3) == 0.75);
        }

        // 23. Ставка 4-го месяца — 60%
        {
            check("monthly_rate(4) = 0.60", monthly_rate(4) == 0.60);
        }

        // 24. Ставка 7-го месяца — 60% (граница)
        {
            check("monthly_rate(7) = 0.60", monthly_rate(7) == 0.60);
        }

        // 25. Ставка 8-го месяца — 45%
        {
            check("monthly_rate(8) = 0.45", monthly_rate(8) == 0.45);
        }

        return results;
    }
}