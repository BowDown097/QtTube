#pragma once
#include <QPushButton>
#include <qttube-plugin/components/settings/settingsstore.h>
#include <quickjs++/value.h>

class QHBoxLayout;
class QLabel;
class QTabWidget;
class QTableWidget;
class QTableWidgetItem;
class QVBoxLayout;

enum class SettingType
{
    Checkbox,
    Group,
    Table,
    Dropdown,
    Button
};

class SettingsTableView : public QWidget
{
    Q_OBJECT
public:
    explicit SettingsTableView(const QString& title, const qjs::value& value);
    void populateFromSettings();
private:
    const qjs::value& m_value;
    qjs::value m_validator;

    QHBoxLayout* m_actionsLayout;
    QPushButton* m_addButton;
    QLabel* m_header;
    QVBoxLayout* m_layout;
    QPushButton* m_removeButton;
    QTableWidget* m_tableWidget;
private slots:
    void addNewRow();
    void removeCurrentRow();
    void validateItemInput(QTableWidgetItem* item);
};

class SettingsTableNavButton : public QPushButton
{
    Q_OBJECT
public:
    explicit SettingsTableNavButton(
        const QString& text, qjs::value&& value, QWidget* parent = nullptr);
private:
    qjs::value m_value;
};

class ScriptPluginSettingsStore : public QtTubePlugin::SettingsStore
{
public:
    qjs::value settings;

    explicit ScriptPluginSettingsStore(qjs::value&& settings)
        : settings(std::move(settings)) {}

    void init() override;
    void save() override;
    QtTubePlugin::SettingsWindow* window() override;
private:
    static void getValue(
        QSettings& qsettings, QString key,
        const qjs::value& value, const qjs::value& type_v, const qjs::value& defaultValue);
    static void setValue(
        QSettings& qsettings, QString key, const qjs::value& value, const qjs::value& type_v);
};

class ScriptPluginSettingsForm : public QtTubePlugin::SettingsWindow
{
    Q_OBJECT
public:
    explicit ScriptPluginSettingsForm(ScriptPluginSettingsStore* store, QWidget* parent = nullptr);
    bool savePending() const override;
    void saveSettings() override;
private:
    ScriptPluginSettingsStore* m_store;
    QVBoxLayout* m_layout;
    QPushButton* m_saveButton;
    QTabWidget* m_tabWidget;
};