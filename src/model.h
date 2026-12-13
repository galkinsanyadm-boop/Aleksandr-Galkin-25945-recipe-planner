#pragma once

#include <array>
#include <string>
#include <vector>

/// @file
/// @brief Recipes, meal plans and menu views.

/// @brief Classes and helpers for the recipe planner.
namespace meals {

/// @brief An ingredient and its amount in a recipe.
struct Ingredient {
    std::string name; ///< Ingredient name.
    double quantity; ///< Positive amount.
    std::string unit; ///< Unit such as grams or teaspoons.
};

/// @brief A recipe with ingredients and optional instructions.
class Recipe {
public:
    /// @brief Creates a recipe and checks its ingredients.
    /// @param id Recipe ID. Use zero for a draft.
    /// @param name Recipe name.
    /// @param ingredients Ingredients in the order they should appear.
    /// @param instructions Cooking steps. An empty string is allowed.
    /// @throws std::invalid_argument If the ID or recipe fields are invalid.
    Recipe(int id, const std::string& name, const std::vector<Ingredient>& ingredients,
           const std::string& instructions);

    /// @return Recipe ID, or zero for a draft.
    int id() const;

    /// @return Recipe name.
    const std::string& name() const;

    /// @return Ingredients in their original order.
    const std::vector<Ingredient>& ingredients() const;

    /// @return Cooking steps, if provided.
    const std::string& instructions() const;

private:
    int id_;
    std::string name_;
    std::vector<Ingredient> ingredients_;
    std::string instructions_;
};

/// @brief Looks up a recipe by ID.
/// @param recipes Recipes to search.
/// @param id ID to find.
/// @return A pointer to the first match, or nullptr if the ID is missing.
const Recipe* findRecipe(const std::vector<Recipe>& recipes, int id);

/// @brief Meal slots available each day.
enum class MealType {
    Breakfast, ///< Morning meal.
    Lunch, ///< Midday meal.
    Dinner ///< Evening meal.
};

constexpr int DaysPerWeek = 7; ///< Number of days in the weekly plan.
constexpr int MealsPerDay = 3; ///< Number of meal slots per day.

/// @param day Day index, with Monday at zero.
/// @return The Russian name of the day.
/// @throws std::invalid_argument If the day is outside the week.
const char* dayName(int day);

/// @param meal Meal slot to look up.
/// @return The Russian name of the meal.
/// @throws std::invalid_argument If the meal type is invalid.
const char* mealName(MealType meal);

/// @brief Recipe assignments for the seven days of the week.
class MealPlan {
public:
    /// @param day Day index, with Monday at zero.
    /// @param meal Meal slot to look up.
    /// @return Assigned recipe ID, or zero for an empty slot.
    /// @throws std::invalid_argument If the day or meal type is invalid.
    int recipeId(int day, MealType meal) const;

    /// @brief Changes the recipe assigned to a meal.
    /// @param day Day index, with Monday at zero.
    /// @param meal Meal slot to change.
    /// @param recipeId Recipe ID to assign. Use zero to clear the slot.
    /// @throws std::invalid_argument If the day or meal is invalid or the ID is negative.
    void setRecipe(int day, MealType meal, int recipeId);

private:
    // A zero recipe ID represents an empty meal.
    std::array<std::array<int, MealsPerDay>, DaysPerWeek> recipes_{};
};

/// @brief One meal slot in the menu.
struct MenuEntry {
    int day; ///< Day index, with Monday at zero.
    MealType meal; ///< Meal slot.
    int recipeId; ///< Assigned recipe ID or zero for an empty slot.
};

/// @brief Shared interface for daily and weekly menus.
class MenuView {
public:
    /// @brief Allows deletion through a pointer to MenuView.
    virtual ~MenuView() = default;

    /// @brief Reads the meal slots shown by this view.
    /// @param plan Weekly plan to read.
    /// @param day Day selected in the planner.
    /// @return Meal slots in display order, including empty slots.
    virtual std::vector<MenuEntry> entries(const MealPlan& plan, int day) const = 0;
};

/// @brief Shows the three meal slots for a single day.
class DayMenuView : public MenuView {
public:
    /// @param plan Weekly plan to read.
    /// @param day Day index, with Monday at zero.
    /// @return Breakfast, lunch and dinner slots for the selected day.
    /// @throws std::invalid_argument If the day is outside the week.
    std::vector<MenuEntry> entries(const MealPlan& plan, int day) const override;
};

/// @brief Shows meal slots from Monday through Sunday.
class WeekMenuView : public MenuView {
public:
    /// @param plan Weekly plan to read.
    /// @param day Selected day passed through the MenuView interface.
    /// @return All 21 meal slots in week order.
    std::vector<MenuEntry> entries(const MealPlan& plan, int day) const override;
};

}
