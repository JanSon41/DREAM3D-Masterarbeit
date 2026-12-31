# DREAM.3D Legacy 6.5.171 – Cu Research Edition

Modifizierte Forschungsfassung. Dieser Branch bereitet einen x64-Release-Build vor. Die Windows-Ausführung und die Eignung zur Weitergabe sind noch offen. Die Validierungsbasis ist der Tree 3dc26c608753e628e9f59f4ccc2f644b158f90b0. Die Skripte prüfen den Vorfahren und die unveränderten Verzeichnisse Source und Resources.

## Lokaler Versuch für Windows 11

1. Einen frischen vollständigen Checkout des Build-Branches verwenden. Visual Studio 2022 mit Desktopentwicklung C++, MSVC v143 x64, Windows SDK und Redistributables, Git, Perl, tar, Python 3.12 x64 und PowerShell 7.3+ bereitstellen. Die vorhandenen Tools müssen unter dem Benutzerkonto verfügbar sein. Keine Systeminstallation von Qt erforderlich. Der SDK-Schritt kompiliert die Open-Source-Ausgabe von Qt unter deren Lizenzbedingungen. Vorab die Voraussetzungen und Lizenzen prüfen.
2. In einem kurzen eigenen Arbeitsverzeichnis auf einem Laufwerk mit viel freiem Speicher arbeiten. Aus dem Repository-Stamm in PowerShell starten. Die Skripte schreiben ausschließlich in den eigenen Build-Bereich, dessen benachbarten Logordner und übliche Benutzer-Caches. Den Build-Ordner zwischen verschiedenen Toolsets oder Änderungen an der Abhängigkeitsdatei wechseln. Keine bestehenden Installationen als Ziel angeben.

~~~powershell
$env:CU_ROOT = Join-Path $HOME 'cu5'
foreach ($step in 'bootstrap','sdk','configure','Libraries','Server','Gui','Applications','test','package','portable') {
    pwsh -NoProfile -File ./Support/CuResearch/run.ps1 $step
    if ($LASTEXITCODE -ne 0) { throw "Fehler in $step" }
}
~~~

3. Nach einem Fehler den ersten fehlerhaften Abschnitt im benachbarten Ordner cu5-logs untersuchen. Für einzelne Abschnitte ist derselbe Aufruf mit dem jeweiligen Namen möglich. Downloads werden beim erneuten Aufruf auf SHA256 geprüft. Ein abweichendes Archiv wird abgewiesen. Die SDK-Kompilierung ist langwierig. Nur das Ergebnis nach bestandenem portable-Schritt verwenden. Die ZIP-Datei und ihre Prüfsumme liegen im Unterverzeichnis out. In einen neuen Ordner entpacken. Keine DLLs oder Plug-ins mit einer offiziellen Installation mischen. Die Programme können dieselben Qt-Benutzereinstellungen verwenden. Für eine strikt getrennte Prüfung ein separates Benutzerprofil wählen.

## Architektur und Risiken

* dependencies.json fixiert Git-Quellen und Archivprüfsummen. Vorgesehen sind CMake 3.31.6, QtBase und QtSvg 5.15.2, Qwt 6.1.4, Eigen 3.4.0, HDF5 1.14.5 mit C++ und 1.10-API sowie zlib 1.3.1 und libharu 2.4.4 (ohne optionalen PNG-Import). Qt und Qwt werden mit demselben MSVC gebaut. SDK und Anwendung verwenden dynamische Release-Laufzeiten. Kein WebEngine, ITK, TBB, Discount oder Python-Binding. Python dient den Tests. DREAM3D_Data enthält nur das externe öffentliche Projekt. Keine zusätzlichen Forschungsdaten erforderlich.
* Die separat ausgecheckten externen Git-Projekte werden anhand der Commit-IDs geprüft. Die Konfiguration erzeugt einen isolierten Checkout ohne Tags am ausgewählten HEAD. Das historische CMP zerlegt git describe an Bindestrichen. Bei einem sprechenden Sicherungstag kann daraus eine ungültige Versionsnummer entstehen. Der tatsächliche Commit steht in BUILD.txt. Nur eingecheckte Quellen werden in die Build-Kopie übernommen.
* filters.csv nennt 18 öffentlich registrierte Klassen und den privaten Filter GenerateEulerColors und ihre Quellorte. DataContainerWriter schreibt auch XDMF. Für die Glättung ist LaplacianSmoothing registriert. MovingFiniteElementSmoothing steht auskommentiert in der Quellliste. Die Plug-ins Generic, Reconstruction und Sampling bleiben zusätzlich verfügbar. EMMPM gehört nicht zum Testumfang.
* Die Tests umfassen das mathematische Zustandsmodell, die UUID und serialisierten Standardparameter des geladenen Filters sowie eine generierte kubische Workshop-Pipeline mit Nachbarn, Orientierungen und IPF-Farben. Je Prozesslauf entsteht ein neuer synthetischer Ausgangszustand. Nur die beiden Wiederholungen ab genau derselben Datei werden auf identische Ergebnisfelder geprüft. Die Kubikdaten verwenden als Toleranzen 1e-12 für normierte double-Summen und Zielfunktionsvergleich, 1e-5 für die Quaternionennorm und 0,1 Grad für die float-Rotationsdarstellung. Die portable Prüfung öffnet die GUI, kontrolliert geladene Module und wiederholt die Pipeline mit reduziertem PATH. Das ersetzt keine Sichtprüfung der GUI oder Tests aller Exportformate auf einer sauberen Windows-VM.
* Längere Pfade, ältere Qt-Quellen, MSVC-Optionen, Syntax historischer CMake-Module, HDF5-Ziele, Qwt-Exporte und fehlende Runtime-DLLs sind mögliche Fehlerquellen. Die erstellte ZIP ist ein Testartefakt. Vor einer Weitergabe die BSD-Hinweise, Qt-LGPL-Pflichten einschließlich korrespondierendem Quellcode, Austauschbarkeit und Lizenztexten, Qwt-Ausnahme, MPL-Hinweise zu Eigen, HDF5- und zlib-Hinweise sowie die Berechtigung zur Auslieferung der MSVC-Laufzeit prüfen. Die gebündelten Hinweise sind keine abschließende Lizenzprüfung. Qt 5.15.2 ist historisch. Nur vertrauenswürdige Testdaten verwenden.

## Gezielter Windows-Test

Nur im öffentlichen Fork JanSon41/DREAM3D-Masterarbeit auf build/windows-cu-research die Kennung in .github/cu-windows-build.trigger bei einem bewusst geplanten Lauf ändern. Ein Push mit dieser Änderung startet bei aktivierten Actions einen Standard-Runner. Zuerst nach einem bereits laufenden Job sehen. Änderungen an Skripten allein starten keinen Lauf. workflow_dispatch bleibt optional, develop wird nicht benötigt. Ausschließlich öffentliche synthetische Eingaben verwenden.

Die ZIP wird intern geprüft und anschließend mit dem Runner verworfen. Technische Diagnosen stehen im Actions-Protokoll. Nur verschlüsselte CMS-Segmente werden für zwei Tage übertragen. Der verschlüsselte Transfer ist ausschließlich für den Inhaber des Empfängerschlüssels vorgesehen. Der Cache enthält nur geprüfte Quellarchive und das öffentliche CMake-Werkzeug. Für ein kompiliertes SDK fehlen noch Weitergabeprüfung und Validierung der Relokation.
