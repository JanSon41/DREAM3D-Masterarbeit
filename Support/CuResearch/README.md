# DREAM.3D Legacy 6.5.171 – Research Edition

Modifizierte Forschungsfassung. Dieser Branch bereitet einen x64-Release-Build vor. Die Windows-Ausführung und die Eignung zur Weitergabe sind noch offen. Die Validierungsbasis ist der Tree abb5ead68fb3dc9d6ab1f5fa194dd485a6265b05. Die Skripte prüfen den Vorfahren und die unveränderten Verzeichnisse Source und Resources.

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
