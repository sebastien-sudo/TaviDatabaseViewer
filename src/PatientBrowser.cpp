#include "PatientBrowser.h"

#include <QVBoxLayout>
#include <QLabel>
#include <QDir>
#include <QFileInfo>
#include <QHeaderView>

PatientBrowser::PatientBrowser(QWidget* parent)
    : QWidget(parent)
{
    setupUI();
    populateTree();
}

void PatientBrowser::setupUI()
{
    auto* layout = new QVBoxLayout(this);
    layout->setContentsMargins(5, 5, 5, 5);

    // Title
    auto* titleLabel = new QLabel("Patient Database");
    titleLabel->setStyleSheet("font-weight: bold; font-size: 14px;");
    layout->addWidget(titleLabel);

    // Filter
    m_filterEdit = new QLineEdit();
    m_filterEdit->setPlaceholderText("Filter patients...");
    m_filterEdit->setClearButtonEnabled(true);
    layout->addWidget(m_filterEdit);

    // Tree widget
    m_treeWidget = new QTreeWidget();
    m_treeWidget->setHeaderLabels({"Name", "Series"});
    m_treeWidget->header()->setStretchLastSection(false);
    m_treeWidget->header()->setSectionResizeMode(0, QHeaderView::Stretch);
    m_treeWidget->header()->setSectionResizeMode(1, QHeaderView::ResizeToContents);
    m_treeWidget->setAlternatingRowColors(true);
    layout->addWidget(m_treeWidget);

    // Connections
    connect(m_treeWidget, &QTreeWidget::itemDoubleClicked,
            this, &PatientBrowser::onItemDoubleClicked);
    connect(m_filterEdit, &QLineEdit::textChanged,
            this, &PatientBrowser::onFilterChanged);
}

void PatientBrowser::populateTree()
{
    m_treeWidget->clear();
    m_itemPaths.clear();

    const QString basePath = "F:/Database";

    // Scan CoroScan directory
    scanDirectory(basePath + "/CoroScan", "CoroScan");

    // Scan FullBodyContrast directory
    scanDirectory(basePath + "/FullBodyContrast", "FullBodyContrast");

    m_treeWidget->expandAll();
}

void PatientBrowser::scanDirectory(const QString& basePath, const QString& category)
{
    QDir baseDir(basePath);
    if (!baseDir.exists()) {
        return;
    }

    // Create category item
    auto* categoryItem = new QTreeWidgetItem(m_treeWidget);
    categoryItem->setText(0, category);
    categoryItem->setExpanded(true);

    // Get patient directories
    QStringList patientDirs = baseDir.entryList(QDir::Dirs | QDir::NoDotAndDotDot, QDir::Name);

    // Sort numerically
    std::sort(patientDirs.begin(), patientDirs.end(), [](const QString& a, const QString& b) {
        return a.toInt() < b.toInt();
    });

    for (const QString& patientId : patientDirs) {
        QString patientPath = basePath + "/" + patientId;
        QDir patientDir(patientPath);

        if (category == "CoroScan") {
            // CoroScan has series subdirectories
            QStringList seriesDirs = patientDir.entryList(QDir::Dirs | QDir::NoDotAndDotDot, QDir::Name);

            // Filter only series directories
            QStringList validSeries;
            for (const QString& dir : seriesDirs) {
                if (dir.startsWith("series")) {
                    QString ctPath = patientPath + "/" + dir + "/mhd/ct.mhd";
                    if (QFileInfo::exists(ctPath)) {
                        validSeries.append(dir);
                    }
                }
            }

            if (!validSeries.isEmpty()) {
                auto* patientItem = new QTreeWidgetItem(categoryItem);
                patientItem->setText(0, "Patient " + patientId);
                patientItem->setText(1, QString::number(validSeries.size()));

                for (const QString& series : validSeries) {
                    QString ctPath = patientPath + "/" + series + "/mhd/ct.mhd";
                    auto* seriesItem = new QTreeWidgetItem(patientItem);
                    seriesItem->setText(0, series);
                    m_itemPaths[seriesItem] = ctPath;
                }
            }
        } else {
            // FullBodyContrast has direct mhd subdirectory
            QString ctPath = patientPath + "/mhd/ct.mhd";
            if (QFileInfo::exists(ctPath)) {
                auto* patientItem = new QTreeWidgetItem(categoryItem);
                patientItem->setText(0, "Patient " + patientId);
                m_itemPaths[patientItem] = ctPath;
            }
        }
    }

    // Update category count
    int totalPatients = categoryItem->childCount();
    categoryItem->setText(1, QString::number(totalPatients) + " patients");
}

void PatientBrowser::onItemDoubleClicked(QTreeWidgetItem* item, int column)
{
    Q_UNUSED(column);

    if (m_itemPaths.contains(item)) {
        emit patientSelected(m_itemPaths[item]);
    }
}

void PatientBrowser::onFilterChanged(const QString& text)
{
    QString filter = text.toLower();

    std::function<bool(QTreeWidgetItem*)> filterItem = [&](QTreeWidgetItem* item) -> bool {
        bool hasVisibleChild = false;

        // Process children first
        for (int i = 0; i < item->childCount(); ++i) {
            if (filterItem(item->child(i))) {
                hasVisibleChild = true;
            }
        }

        // Check if this item matches
        bool matches = item->text(0).toLower().contains(filter);

        // Show if matches or has visible children
        bool visible = matches || hasVisibleChild || filter.isEmpty();
        item->setHidden(!visible);

        return visible;
    };

    for (int i = 0; i < m_treeWidget->topLevelItemCount(); ++i) {
        filterItem(m_treeWidget->topLevelItem(i));
    }
}
