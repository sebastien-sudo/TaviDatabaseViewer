#pragma once

#include <QWidget>
#include <QTreeWidget>
#include <QLineEdit>
#include <QMap>
#include <QString>

class PatientBrowser : public QWidget
{
    Q_OBJECT

public:
    explicit PatientBrowser(QWidget* parent = nullptr);

signals:
    void patientSelected(const QString& ctFilePath);

private slots:
    void onItemDoubleClicked(QTreeWidgetItem* item, int column);
    void onFilterChanged(const QString& text);

private:
    void setupUI();
    void populateTree();
    void scanDirectory(const QString& basePath, const QString& category);

    QTreeWidget* m_treeWidget;
    QLineEdit* m_filterEdit;

    // Maps tree items to file paths
    QMap<QTreeWidgetItem*, QString> m_itemPaths;
};
