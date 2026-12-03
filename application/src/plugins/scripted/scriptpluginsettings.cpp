#include "scriptpluginsettings.hpp"
#include "utils/quickjs/qjsutils.hpp"
#include "utils/quickjs/qt_js_traits.hpp"
#include <QBoxLayout>
#include <QCheckBox>
#include <QComboBox>
#include <QHeaderView>
#include <QGroupBox>
#include <QLabel>
#include <QMessageBox>
#include <QPointer>
#include <QScrollArea>
#include <QTabWidget>
#include <QTableWidget>

namespace
{
    template<typename Layout, typename... Args>
    void insertValueWidget(
        const QString& key, qjs::value value, const qjs::value& label_v, const qjs::value& type_v,
        QWidget* parentWidget, Layout* parentLayout, Args... layoutArgs)
    {
        auto label = QJSUtils::getStringStrict<QString>(label_v);
        auto tooltip = QJSUtils::getStringStrict<QString>(value["tooltip"], "", "");
        auto type = type_v.as<SettingType>();

        if (type == SettingType::Checkbox)
        {
            QCheckBox* checkBox = new QCheckBox(label, parentWidget);
            checkBox->setChecked(value["value"].as<bool>());
            checkBox->setObjectName(key);
            checkBox->setToolTip(tooltip);
            parentLayout->addWidget(checkBox, layoutArgs...);
        }
        else if (type == SettingType::Group)
        {
            QGroupBox* groupBox = new QGroupBox(label, parentWidget);
            groupBox->setAlignment(Qt::AlignCenter);
            groupBox->setObjectName(key);
            parentLayout->addWidget(groupBox, layoutArgs...);

            QGridLayout* groupBoxLayout = new QGridLayout(groupBox);
            auto items = value["items"].as<QList<qjs::value>>();
            for (qsizetype i = 0; i < items.size(); ++i)
            {
                QString itemKey = items[i]["key"].as<QString>();
                insertValueWidget(
                    itemKey, value["value"][itemKey], items[i]["label"], items[i]["type"],
                    groupBox, groupBoxLayout, i / 2, i % 2);
            }
        }
        else if (type == SettingType::Table)
        {
            QWidget* buttonLayoutWrapper = new QWidget(parentWidget);
            QHBoxLayout* buttonLayout = new QHBoxLayout(buttonLayoutWrapper);
            buttonLayout->setContentsMargins(0, 0, 0, 0);
            parentLayout->addWidget(buttonLayoutWrapper, layoutArgs...);

            auto* button = new SettingsTableNavButton(label, std::move(value), parentWidget);
            button->setObjectName(key);

            buttonLayout->addWidget(button);
            buttonLayout->addStretch();
        }
        else if (type == SettingType::Dropdown)
        {
            QWidget* dropdownLayoutWrapper = new QWidget(parentWidget);
            QHBoxLayout* dropdownLayout = new QHBoxLayout(dropdownLayoutWrapper);
            dropdownLayout->setContentsMargins(0, 0, 0, 0);
            dropdownLayout->setSpacing(15);
            parentLayout->addWidget(dropdownLayoutWrapper, layoutArgs...);

            QLabel* dropdownLabel = new QLabel(label, parentWidget);
            dropdownLabel->setToolTip(tooltip);
            dropdownLayout->addWidget(dropdownLabel);

            auto items = value["items"].as<QStringList>();
            int currentItem = std::max<int>(0, items.indexOf(value["value"].as<QString>()));

            QComboBox* comboBox = new QComboBox(parentWidget);
            comboBox->addItems(items);
            comboBox->setCurrentIndex(currentItem);
            comboBox->setToolTip(tooltip);
            comboBox->setObjectName(key);

            dropdownLayout->addWidget(comboBox);
            dropdownLayout->addStretch();
        }
        else if (type == SettingType::Button)
        {
            QWidget* buttonLayoutWrapper = new QWidget(parentWidget);
            QHBoxLayout* buttonLayout = new QHBoxLayout(buttonLayoutWrapper);
            buttonLayout->setContentsMargins(0, 0, 0, 0);
            parentLayout->addWidget(buttonLayoutWrapper, layoutArgs...);

            QPushButton* button = new QPushButton(label, parentWidget);
            button->setObjectName(key);

            buttonLayout->addWidget(button);
            buttonLayout->addStretch();

            QObject::connect(button, &QPushButton::clicked, button, [value = std::move(value)] {
                value.invoke();
            });
        }
    }

    void writeSettingsFrom(const qjs::value& settings, std::ranges::range auto&& widgets)
    {
        for (QWidget* widget : widgets)
        {
            if (auto* checkBox = qobject_cast<QCheckBox*>(widget))
            {
                settings[checkBox->objectName()]["value"] = checkBox->isChecked();
            }
            else if (auto* comboBox = qobject_cast<QComboBox*>(widget))
            {
                settings[comboBox->objectName()]["value"] = comboBox->currentText();
            }
            else if (auto* groupBox = qobject_cast<QGroupBox*>(widget))
            {
                writeSettingsFrom(
                    settings[groupBox->objectName()]["value"],
                    groupBox->findChildren<QWidget*>(Qt::FindDirectChildrenOnly));
            }
        }
    }
}

SettingsTableView::SettingsTableView(const QString& title, const qjs::value& value)
    : QWidget(nullptr),
      m_value(value),
      m_validator(value["validator"]),
      m_actionsLayout(new QHBoxLayout),
      m_addButton(new QPushButton("Add", this)),
      m_header(new QLabel(this)),
      m_layout(new QVBoxLayout(this)),
      m_removeButton(new QPushButton("Remove", this)),
      m_tableWidget(new QTableWidget(this))
{
    resize(600, 500);
    setAttribute(Qt::WA_DeleteOnClose);
    setWindowTitle(title);

    m_header->setWordWrap(true);
    m_header->setText(QJSUtils::getStringStrict<QString>(value["header"], "", ""));

    m_tableWidget->setSelectionBehavior(QTableWidget::SelectRows);
    m_tableWidget->setSelectionMode(QTableWidget::SingleSelection);
    m_tableWidget->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);

    m_actionsLayout->setContentsMargins(0, 0, 0, 0);
    m_actionsLayout->addStretch();
    m_actionsLayout->addWidget(m_addButton);
    m_actionsLayout->addWidget(m_removeButton);
    m_actionsLayout->addStretch();

    m_layout->addWidget(m_header);
    m_layout->addWidget(m_tableWidget);
    m_layout->addLayout(m_actionsLayout);

    connect(m_addButton, &QPushButton::clicked, this, &SettingsTableView::addNewRow);
    connect(m_removeButton, &QPushButton::clicked, this, &SettingsTableView::removeCurrentRow);
    connect(m_tableWidget, &QTableWidget::itemChanged, this, &SettingsTableView::validateItemInput);
}

void SettingsTableView::addNewRow()
{
    m_tableWidget->insertRow(m_tableWidget->rowCount());
}

void SettingsTableView::populateFromSettings()
{
    QSignalBlocker blocker(m_tableWidget);

    auto columns = m_value["columns"].as<QStringList>();
    m_tableWidget->setColumnCount(columns.size());
    for (qsizetype i = 0; i < columns.size(); ++i)
        m_tableWidget->setHorizontalHeaderItem(i, new QTableWidgetItem(columns[i]));

    for (const auto& entry : m_value["value"].as<std::vector<QStringList>>())
    {
        addNewRow();
        for (qsizetype i = 0; i < entry.size(); ++i)
            m_tableWidget->setItem(m_tableWidget->rowCount() - 1, i, new QTableWidgetItem(entry[i]));
    }
}

void SettingsTableView::removeCurrentRow()
{
    QItemSelectionModel* selModel = m_tableWidget->selectionModel();
    if (!selModel->hasSelection())
        return;

    int row = selModel->selectedRows().constFirst().row();
    m_value["value"].invoke_member("splice", row, 1);
    m_tableWidget->removeRow(row);
}

void SettingsTableView::validateItemInput(QTableWidgetItem* item)
{
    const QString text = item->text();
    if (text.isEmpty())
        return;

    if (QList<QTableWidgetItem*> hits = m_tableWidget->findItems(text, Qt::MatchFixedString);
        std::ranges::count(hits, item->column(), &QTableWidgetItem::column) > 1)
    {
        QMessageBox::critical(this, "Duplicate", "An entry for \"" % text % "\" already exists.");
        m_tableWidget->removeRow(item->row());
    }
    else if (m_validator.is_function())
    {
        QPersistentModelIndex index = m_tableWidget->indexFromItem(item);
        m_validator.invoke_then([self = QPointer(this), index, text](bool valid) {
            if (!self || !index.isValid())
                return;

            QTableWidgetItem* item = self->m_tableWidget->item(index.row(), index.column());
            if (!item || item->text() != text)
                return;

            if (valid)
            {
                self->m_value["value"][item->row()][item->column()] = text;
            }
            else
            {
                QMessageBox::critical(self.get(), "Invalid", '\"' % text % "\" is invalid.");
                self->m_tableWidget->removeRow(item->row());
            }
        }, text, item->column());
    }
    else
    {
        m_value["value"][item->row()][item->column()] = text;
    }
}

SettingsTableNavButton::SettingsTableNavButton(
    const QString& text, qjs::value&& value, QWidget* parent)
    : QPushButton(text, parent), m_value(std::move(value))
{
    connect(this, &QPushButton::clicked, this, [this] {
        try
        {
            SettingsTableView* tableView = new SettingsTableView(this->text(), m_value);
            tableView->setAttribute(Qt::WA_DeleteOnClose);
            tableView->show();
            tableView->populateFromSettings();
        }
        catch (const qjs::exception& ex)
        {
            QMessageBox::critical(nullptr, "Error", QString::fromStdString(ex.get_message()));
        }
    });
}

ScriptPluginSettingsForm::ScriptPluginSettingsForm(
    ScriptPluginSettingsStore* store, QWidget* parent)
    : QtTubePlugin::SettingsWindow(parent),
      m_store(store),
      m_layout(new QVBoxLayout(this)),
      m_saveButton(new QPushButton("Save", this)),
      m_tabWidget(new QTabWidget(this))
{
    resize(500, 350);

    using pair = std::pair<QString, std::vector<std::pair<QString, qjs::value>>>;
    std::vector<pair> categories;

    for (auto& [key, value] : m_store->settings.property_entries<QString, qjs::value>())
    {
        auto category = QJSUtils::getStringStrict<QString>(value["category"]);
        if (auto it = std::ranges::find(categories, category, &pair::first); it != categories.end())
        {
            it->second.emplace_back(std::move(key), std::move(value));
        }
        else
        {
            categories.emplace_back(
                std::move(category),
                std::vector { std::make_pair(std::move(key), std::move(value)) });
        }
    }

    for (auto& [category, values] : categories)
    {
        QWidget* widget = new QWidget;

        QVBoxLayout* baseLayout = new QVBoxLayout(widget);
        baseLayout->setContentsMargins(0, 0, 0, 0);
        baseLayout->setSpacing(0);

        QScrollArea* scrollArea = new QScrollArea(widget);
        scrollArea->setWidgetResizable(true);
        baseLayout->addWidget(scrollArea);

        QWidget* scrollWidget = new QWidget;
        scrollWidget->setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Maximum);
        scrollArea->setWidget(scrollWidget);

        QVBoxLayout* tabLayout = new QVBoxLayout(scrollArea->widget());
        tabLayout->setContentsMargins(10, 10, 10, 10);
        tabLayout->setSpacing(10);

        for (auto& [key, value] : values)
        {
            qjs::value label = value["label"];
            qjs::value type = value["type"];
            insertValueWidget(key, std::move(value), label, type, scrollArea->widget(), tabLayout);
        }

        m_tabWidget->addTab(widget, category);
    }

    m_layout->addWidget(m_tabWidget);
    m_layout->addWidget(m_saveButton);

    setupSaveButton(m_saveButton, true);
}

bool ScriptPluginSettingsForm::savePending() const
{
    return m_saveButton->isEnabled();
}

void ScriptPluginSettingsForm::saveSettings()
{
    try
    {
        writeSettingsFrom(
            m_store->settings,
            m_tabWidget->findChildren<QScrollArea*>()
                | std::views::transform([](QScrollArea* area) {
                    return area->widget()->findChildren<QWidget*>(Qt::FindDirectChildrenOnly);
                  })
                | std::views::join
        );
        m_store->save();
    }
    catch (const qjs::exception& ex)
    {
        QMessageBox::critical(nullptr, "Error", QString::fromStdString(ex.get_message()));
    }
}

void ScriptPluginSettingsStore::init()
{
    QSettings qsettings(configPath(), QSettings::IniFormat);
    for (auto& [key, value] : settings.property_entries<QString, qjs::value>())
        getValue(qsettings, std::move(key), value, value["type"], value["default"]);
}

void ScriptPluginSettingsStore::save()
{
    QSettings qsettings(configPath(), QSettings::IniFormat);
    for (auto& [key, value] : settings.property_entries<QString, qjs::value>())
        setValue(qsettings, std::move(key), value, value["type"]);
}

void ScriptPluginSettingsStore::getValue(
    QSettings& qsettings, QString key,
    const qjs::value& value, const qjs::value& type_v, const qjs::value& defaultValue)
{
    auto type = type_v.as<SettingType>();
    if (type == SettingType::Button)
        return;

    // if we're in a top-level value, prepend its category
    if (!key.contains('/'))
    {
        key.prepend('/');
        key.prepend(QJSUtils::getStringStrict<QString>(value["category"]));
    }

    if (type == SettingType::Checkbox)
    {
        value["value"] = qsettings.value(key, defaultValue.as<bool>()).toBool();
    }
    else if (type == SettingType::Group)
    {
        qjs::value innerValue(value.ctx, JS_NewObject(value.ctx));

        for (const qjs::value& item : value["items"].as<std::vector<qjs::value>>())
        {
            QString itemKey = item["key"].as<QString>();
            qjs::value innerValue2(value.ctx, JS_NewObject(value.ctx));
            getValue(qsettings, key + '/' + itemKey, innerValue2, item["type"], item["default"]);
            innerValue[itemKey] = std::move(innerValue2);
        }

        value["value"] = std::move(innerValue);
    }
    else if (type == SettingType::Table)
    {
        QStringList selections;
        readIntoList(qsettings, selections, key, "value");

        if (selections.isEmpty())
            if (defaultValue.is_array())
                selections = defaultValue.as<QStringList>();

        value["value"] = std::move(selections);
    }
    else if (type == SettingType::Dropdown)
    {
        if (QVariant setting = qsettings.value(key); setting.isValid())
            value["value"] = setting.toString();
        else if (defaultValue.is_string())
            value["value"] = defaultValue.as<std::string>();
        else
            value["value"] = value["items"][0].as<std::string>();
    }
}

void ScriptPluginSettingsStore::setValue(
    QSettings& qsettings, QString key, const qjs::value& value, const qjs::value& type_v)
{
    auto type = type_v.as<SettingType>();
    if (type == SettingType::Button)
        return;

    // if we're in a top-level value, prepend its category
    if (!key.contains('/'))
    {
        key.prepend('/');
        key.prepend(QJSUtils::getStringStrict<QString>(value["category"]));
    }

    if (type == SettingType::Checkbox)
    {
        qsettings.setValue(key, value["value"].as<bool>());
    }
    else if (type == SettingType::Group)
    {
        for (const qjs::value& item : value["items"].as<std::vector<qjs::value>>())
        {
            QString itemKey = item["key"].as<QString>();
            setValue(qsettings, key + '/' + itemKey, value["value"][itemKey], item["type"]);
        }
    }
    else if (type == SettingType::Table)
    {
        writeList(qsettings, value["value"].as<QStringList>(), key, "value");
    }
    else if (type == SettingType::Dropdown)
    {
        qsettings.setValue(key, value["value"].as<QString>());
    }
}

QtTubePlugin::SettingsWindow* ScriptPluginSettingsStore::window()
{
    try
    {
        return new ScriptPluginSettingsForm(this);
    }
    catch (const qjs::exception& ex)
    {
        QMessageBox::critical(nullptr, "JS Error", QString::fromStdString(ex.get_message()));
        return nullptr;
    }
}