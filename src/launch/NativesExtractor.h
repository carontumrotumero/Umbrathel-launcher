#pragma once
#include <QString>
#include "VersionJson.h"

namespace NativesExtractor {

// Extrae los .dll/.so/.dylib de los jars "natives-*" a destDir. Usa herramientas del
// sistema (PowerShell Expand-Archive en Windows, unzip en Linux) para no vendorizar
// una libreria de descompresion zip.
bool extractAll(const ResolvedVersion &version, const QString &librariesDir, const QString &destDir,
                 QString *errorOut = nullptr);

} // namespace NativesExtractor
