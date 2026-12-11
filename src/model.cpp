#include "model.h"

#include <algorithm>
#include <cmath>
#include <stdexcept>

namespace meals {

namespace {

bool hasText(const std::string& text) {
    return text.find_first_not_of(" \t\n\r\f\v") != std::string::npos;
}

int dayIndex(int day) {
    if (day < 0 || day >= DaysPerWeek) {
        throw std::invalid_argument("Неверный день недели");
    }
    return day;
}

int mealIndex(MealType meal) {
    int index = static_cast<int>(meal);
    if (index < 0 || index >= MealsPerDay) {
        throw std::invalid_argument("Неверный приём пищи");
    }
    return index;
}

void appendDayEntries(std::vector<MenuEntry>& entries, const MealPlan& plan, int day) {
    for (int index = 0; index < MealsPerDay; ++index) {
        MealType meal = static_cast<MealType>(index);
        entries.push_back({day, meal, plan.recipeId(day, meal)});
    }
}

}

Recipe::Recipe(int id, const std::string& name, const std::vector<Ingredient>& ingredients,
               const std::string& instructions)
    : id_(id), name_(name), ingredients_(ingredients), instructions_(instructions) {
    if (id < 0) {
        throw std::invalid_argument("Номер рецепта не может быть отрицательным");
    }
    if (!hasText(name)) {
        throw std::invalid_argument("Введите название рецепта");
    }
    if (ingredients.empty()) {
        throw std::invalid_argument("Добавьте хотя бы один ингредиент");
    }
    for (const Ingredient& ingredient : ingredients) {
        if (!hasText(ingredient.name)) {
            throw std::invalid_argument("Введите название ингредиента");
        }
        if (!std::isfinite(ingredient.quantity) || ingredient.quantity <= 0) {
            throw std::invalid_argument("Количество ингредиента должно быть положительным");
        }
        if (!hasText(ingredient.unit)) {
            throw std::invalid_argument("Введите единицу измерения");
        }
    }
}

int Recipe::id() const {
    return id_;
}

const std::string& Recipe::name() const {
    return name_;
}

const std::vector<Ingredient>& Recipe::ingredients() const {
    return ingredients_;
}

const std::string& Recipe::instructions() const {
    return instructions_;
}

const Recipe* findRecipe(const std::vector<Recipe>& recipes, int id) {
    std::vector<Recipe>::const_iterator found = std::find_if(
        recipes.begin(), recipes.end(), [id](const Recipe& recipe) {
            return recipe.id() == id;
        });
    if (found == recipes.end()) {
        return nullptr;
    }
    return &*found;
}

const char* dayName(int day) {
    constexpr const char* names[DaysPerWeek] = {
        "Понедельник", "Вторник", "Среда", "Четверг", "Пятница", "Суббота", "Воскресенье"
    };
    return names[dayIndex(day)];
}

const char* mealName(MealType meal) {
    constexpr const char* names[MealsPerDay] = {"Завтрак", "Обед", "Ужин"};
    return names[mealIndex(meal)];
}

int MealPlan::recipeId(int day, MealType meal) const {
    return recipes_[dayIndex(day)][mealIndex(meal)];
}

void MealPlan::setRecipe(int day, MealType meal, int recipeId) {
    if (recipeId < 0) {
        throw std::invalid_argument("Номер рецепта не может быть отрицательным");
    }
    recipes_[dayIndex(day)][mealIndex(meal)] = recipeId;
}

std::vector<MenuEntry> DayMenuView::entries(const MealPlan& plan, int day) const {
    std::vector<MenuEntry> result;
    appendDayEntries(result, plan, day);
    return result;
}

std::vector<MenuEntry> WeekMenuView::entries(const MealPlan& plan, int) const {
    std::vector<MenuEntry> result;
    for (int day = 0; day < DaysPerWeek; ++day) {
        appendDayEntries(result, plan, day);
    }
    return result;
}

}
