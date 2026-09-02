#pragma once
#include <QDialog>
#include <QString>

// Reemplazo de QMessageBox con el diseño propio de Voxelix (iconos y tema propios en vez
// del chrome nativo del SO). Misma API estatica que QMessageBox para que sea un
// reemplazo directo en todo el codigo.
class AppDialog {
public:
    static void information(QWidget *parent, const QString &title, const QString &text);
    static void warning(QWidget *parent, const QString &title, const QString &text);
    static void critical(QWidget *parent, const QString &title, const QString &text);
    // true = Si/Continuar, false = No/Cancelar
    static bool question(QWidget *parent, const QString &title, const QString &text,
                          const QString &yesText = "Si", const QString &noText = "No");
};
