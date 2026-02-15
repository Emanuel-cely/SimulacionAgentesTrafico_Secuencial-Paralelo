@echo off
echo ============================================
echo   COMPILACION Y EJECUCION DE SIMULACION
echo ============================================
echo.

echo [1/2] Compilando version secuencial...
g++ secuencial.cpp -o secuencial.exe -O3
if %errorlevel% neq 0 (
    echo ERROR: Fallo la compilacion secuencial
    pause
    exit /b 1
)
echo OK - secuencial.exe creado
echo.

echo [2/2] Compilando version paralela...
g++ -fopenmp paralelo.cpp -o paralelo.exe -O3
if %errorlevel% neq 0 (
    echo ERROR: Fallo la compilacion paralela
    pause
    exit /b 1
)
echo OK - paralelo.exe creado
echo.

echo ============================================
echo   EJECUTANDO SIMULACIONES
echo ============================================
echo.

echo [PASO 1] Ejecutando version SECUENCIAL...
echo --------------------------------------------
secuencial.exe
echo.

for /f %%i in (tiempo_secuencial.txt) do set TIEMPO_SEC=%%i

echo ============================================
echo   EJECUTANDO VERSION PARALELA
echo   CON DIFERENTES NUMEROS DE HILOS
echo ============================================
echo.

echo hilos,tiempo,speedup,eficiencia > resultados_completos.csv

for %%h in (1 2 4 6 8 12) do (
    echo.
    echo [PASO 2.%%h] Ejecutando con %%h hilos...
    echo --------------------------------------------
    set OMP_NUM_THREADS=%%h
    paralelo.exe %TIEMPO_SEC%
    
    for /f "skip=1 tokens=*" %%a in (metricas_paralelo.csv) do (
        echo %%a >> resultados_completos.csv
    )
)

echo.
echo ============================================
echo   SIMULACIONES COMPLETADAS
echo ============================================
echo.
echo Archivos generados:
echo   - secuencial.exe
echo   - paralelo.exe
echo   - datos_secuencial.csv
echo   - datos_paralelo.csv
echo   - tiempo_secuencial.txt
echo   - metricas_paralelo.csv
echo   - resultados_completos.csv
echo.
echo Para generar graficas, ejecute: python generar_graficas.py
echo.
pause