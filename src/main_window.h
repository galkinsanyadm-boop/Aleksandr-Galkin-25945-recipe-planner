#ifndef MAIN_WINDOW_H
#define MAIN_WINDOW_H

#include "model.h"

#include <QMainWindow>
#include <vector>

/// @file
/// @brief Main window for the recipe catalog and meal planner.

class QComboBox;
class QLabel;
class QLineEdit;
class QListWidget;
class QPlainTextEdit;
class QPushButton;
class QStackedWidget;
class QTableWidget;

namespace meals {

class Storage;

/// @brief Qt window with the recipe catalog and weekly planner.
class MainWindow : public QMainWindow {
public:
    /// @brief Opens the window with saved recipes and meal assignments.
    /// @param storage Storage that stays open for the lifetime of the window.
    /// @param parent Optional parent widget.
    explicit MainWindow(Storage& storage, QWidget* parent = nullptr);

private:
    QWidget* createRecipePage();
    QWidget* createPlannerPage();
    void addIngredientRow();
    void beginRecipe();
    void closeRecipeForm();
    void addRecipeToLists(const Recipe& recipe);
    void showRecipe();
    void saveRecipe();
    void updateMealChoice();
    void updateMenu();
    void saveMeal(int recipeId);

    Storage& storage_;
    std::vector<Recipe> recipes_;
    MealPlan plan_;

    QListWidget* recipeList_ = nullptr;
    QPushButton* newRecipeButton_ = nullptr;
    QStackedWidget* recipePages_ = nullptr;
    QLabel* recipeTitle_ = nullptr;
    QPlainTextEdit* recipeDetails_ = nullptr;
    QLineEdit* recipeName_ = nullptr;
    QTableWidget* ingredients_ = nullptr;
    QPlainTextEdit* instructions_ = nullptr;
    QLabel* recipeStatus_ = nullptr;
    QComboBox* dayChoice_ = nullptr;
    QComboBox* viewChoice_ = nullptr;
    QComboBox* mealChoice_ = nullptr;
    QComboBox* recipeChoice_ = nullptr;
    QPushButton* saveMealButton_ = nullptr;
    QPushButton* removeMealButton_ = nullptr;
    QTableWidget* menuTable_ = nullptr;
    QLabel* plannerStatus_ = nullptr;
};

}

#endif
