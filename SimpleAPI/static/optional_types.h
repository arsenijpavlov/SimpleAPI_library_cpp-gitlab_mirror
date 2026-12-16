#pragma once

// NOTE: "IWYU pragma: keep" спрячет лишнее предупреждение от clangd
#include "base.h"          // IWYU pragma: keep
#include "../meta/meta_same_types_validators.h"
#include "../meta/meta_lambda_validators.h"
#include "../meta/meta_static_config_IO_selector.h"
#include "../meta/lambda_executers.h"
#include <string>
#include <type_traits>
#include "../config/Config.h"


namespace simpleapi {
namespace tools {

template<typename T>
struct ConfigTypeTraits<T, typename std::enable_if<meta::is_optional<T>::value>::type>
{
    /* данный класс работает сразу с двумя значениями
     *  1) <key>_optional - включение опции (true/false)
     *  2) <key>          - фактическое значение
     */
    static constexpr const char* opt_str = "_optional";

    static bool load(const Config& config, const std::string& key, T& field)
    {
        // std::cout << "[debug] load optional key=\"" << key << "\"" << std::endl;

        using Type = typename T::type; // извлекаем внутренний тип, хранящийся в Optional<>
        std::string temp_key = key + opt_str;

        // считываем параметр опциональности
        if(config.isMapContainer() && config.containsKey(temp_key)) {
            if(!config.is_can_get<bool>(temp_key)){
                static_config_error_str = "incorrect type for [" + temp_key + "]\n";
                return false;
            }

            if(config.get<bool>(temp_key)) {
                // считываем опциональный параметр
                if(config.containsKey(key)) {
                    Type temp_value;
                    if(!Loader(config[key], temp_value)) {
                        static_config_error_str += "inner loader for [" + key + "] failed\n";
                        return false;
                    }
                    field = temp_value;
                }

            } else {
                // параметр отключён
                field.unset();
            }
        }

        return true;
    }

    template<typename Lambda, typename... Args,
             typename std::enable_if<meta::is_variadic_lambda_callable<Lambda, T&&, std::string&&>::value, int>::type = 0>
    static bool load(const Config& config, const std::string& key, T& field, Lambda lambda, Args&&... args)
    {
        // std::cout << "[debug] load optional key=\"" << key << "\"" << std::endl;

        using Type = typename T::type; // извлекаем внутренний тип, хранящийся в Optional<>
        std::string temp_key = key + opt_str;

        // считываем параметр опциональности
        if(config.isMapContainer() && config.containsKey(temp_key)) {
            if(!config.is_can_get<bool>(temp_key)) {
                static_config_error_str = "incorrect type for [" + temp_key + "]\n";
                return false;
            }

            if(config.get<bool>(temp_key)) {
                // считываем опциональный параметр
                if(config.containsKey(key)) {
                    Type temp_value;
                    if(!Loader(config[key], temp_value)) {
                        static_config_error_str += "inner loader for [" + key + "] failed\n";
                        return false;
                    }

                    if(!ExecuteValidator(lambda, temp_value, key)) {
                        static_config_error_str = "validate for optional [" + key + "] failed\n";
                        return false;
                    }

                    field = temp_value;
                }
            } else {
                // параметр отключён
                field.unset();
            }
        }

        return true;
    }

    // комментарии учитываются только при записи
    static void save(Config& config, const std::string& key, const T& field,
                     const std::string& prefix_comment = "",
                     const std::string& suffix_comment = "")
    {
        // std::cout << "[debug] save optional key=\"" << key << "\"" << std::endl;

        using Type = typename T::type; // извлекаем внутренний тип, хранящийся в Optional<>

        // сохраняем параметр опциональности
        config[key + opt_str] = field.isValid();
        config[key + opt_str].setSuffixComment("[true/false]");

        // сохраняем опциональные данные
        // даже значение отключенного типа даёт достаточно информации пользователю конфига для примера заполнения
        config[key] = Saver(field.value(), prefix_comment, suffix_comment);

        config[key].setComment(prefix_comment, suffix_comment);
    }

    static bool compare(const T& field, const T& other)
    {
        return utils::CompareIfPossible(field, other);
    }
};

} // namespace tools
} // namespace simpleapi
