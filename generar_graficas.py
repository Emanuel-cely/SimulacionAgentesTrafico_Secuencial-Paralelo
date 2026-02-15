# Realizado por:
# EDISON ANDREY SANCHEZ JIMENEZ 
# EMANUEL ORLANDO CELY RINCON 

import pandas as pd
import matplotlib.pyplot as plt
import seaborn as sns
import numpy as np
import os

sns.set_style("whitegrid")
plt.rcParams['figure.figsize'] = (10, 6)
plt.rcParams['font.size'] = 11

def crear_directorio_graficas():
    """Crear directorio para guardar gráficas"""
    if not os.path.exists('graficas'):
        os.makedirs('graficas')
    print("Directorio 'graficas/' creado/verificado")

def grafica_flujo_tiempo():
    """Gráfica 1: Flujo promedio vs tiempo de simulación"""
    print("\n[1/6] Generando gráfica de flujo vs tiempo...")
    
    try:
        datos_sec = pd.read_csv('datos_secuencial.csv')
        
        plt.figure(figsize=(12, 6))
        plt.plot(datos_sec['paso'], datos_sec['flujo'], 
                linewidth=1.5, color='#2E86AB', alpha=0.8)
        
        ventana = 100
        flujo_suavizado = datos_sec['flujo'].rolling(window=ventana).mean()
        plt.plot(datos_sec['paso'], flujo_suavizado, 
                linewidth=2.5, color='#A23B72', label=f'Media móvil ({ventana} pasos)')
        
        plt.xlabel('Paso de simulación', fontsize=12, fontweight='bold')
        plt.ylabel('Flujo (movimientos/paso)', fontsize=12, fontweight='bold')
        plt.title('Flujo de Vehículos durante la Simulación', 
                 fontsize=14, fontweight='bold', pad=20)
        plt.legend()
        plt.grid(True, alpha=0.3)
        plt.tight_layout()
        plt.savefig('graficas/1_flujo_vs_tiempo.png', dpi=300, bbox_inches='tight')
        plt.close()
        print("✓ Guardada: graficas/1_flujo_vs_tiempo.png")
    except Exception as e:
        print(f"✗ Error: {e}")

def grafica_vehiculos_detenidos():
    """Gráfica 2: Vehículos detenidos vs tiempo"""
    print("\n[2/6] Generando gráfica de vehículos detenidos...")
    
    try:
        datos_sec = pd.read_csv('datos_secuencial.csv')
        
        plt.figure(figsize=(12, 6))
        plt.plot(datos_sec['paso'], datos_sec['detenidos'], 
                linewidth=1.5, color='#F18F01', alpha=0.8)
        
        ventana = 100
        detenidos_suavizado = datos_sec['detenidos'].rolling(window=ventana).mean()
        plt.plot(datos_sec['paso'], detenidos_suavizado, 
                linewidth=2.5, color='#C73E1D', label=f'Media móvil ({ventana} pasos)')
        
        plt.xlabel('Paso de simulación', fontsize=12, fontweight='bold')
        plt.ylabel('Vehículos detenidos', fontsize=12, fontweight='bold')
        plt.title('Evolución de Vehículos Detenidos', 
                 fontsize=14, fontweight='bold', pad=20)
        plt.legend()
        plt.grid(True, alpha=0.3)
        plt.tight_layout()
        plt.savefig('graficas/2_vehiculos_detenidos.png', dpi=300, bbox_inches='tight')
        plt.close()
        print("✓ Guardada: graficas/2_vehiculos_detenidos.png")
    except Exception as e:
        print(f"✗ Error: {e}")

def grafica_speedup():
    """Gráfica 3: Speedup vs número de hilos"""
    print("\n[3/6] Generando gráfica de speedup...")
    
    try:
        resultados = pd.read_csv('resultados_completos.csv')
        
        plt.figure(figsize=(10, 7))
        
        plt.plot(resultados['hilos'], resultados['speedup'], 
                marker='o', markersize=10, linewidth=2.5, 
                color='#006BA6', label='Speedup real')
        
        speedup_ideal = resultados['hilos']
        plt.plot(resultados['hilos'], speedup_ideal, 
                linestyle='--', linewidth=2, color='#DC143C', 
                label='Speedup ideal (lineal)', alpha=0.7)
        
        plt.xlabel('Número de hilos', fontsize=12, fontweight='bold')
        plt.ylabel('Speedup', fontsize=12, fontweight='bold')
        plt.title('Speedup vs Número de Hilos', 
                 fontsize=14, fontweight='bold', pad=20)
        plt.legend(fontsize=11)
        plt.grid(True, alpha=0.3)
        plt.xticks(resultados['hilos'])
        
        for i, row in resultados.iterrows():
            plt.annotate(f'{row["speedup"]:.2f}x', 
                        (row['hilos'], row['speedup']),
                        textcoords="offset points", 
                        xytext=(0,10), ha='center', fontsize=9)
        
        plt.tight_layout()
        plt.savefig('graficas/3_speedup.png', dpi=300, bbox_inches='tight')
        plt.close()
        print("✓ Guardada: graficas/3_speedup.png")
    except Exception as e:
        print(f"✗ Error: {e}")

def grafica_eficiencia():
    """Gráfica 4: Eficiencia vs número de hilos"""
    print("\n[4/6] Generando gráfica de eficiencia...")
    
    try:
        resultados = pd.read_csv('resultados_completos.csv')
        
        if 'eficiencia' not in resultados.columns:
            resultados['eficiencia'] = resultados['speedup'] / resultados['hilos']
        
        plt.figure(figsize=(10, 7))
        
        eficiencia_pct = resultados['eficiencia'] * 100
        
        plt.plot(resultados['hilos'], eficiencia_pct, 
                marker='s', markersize=10, linewidth=2.5, 
                color='#16A085')
        
        plt.axhline(y=100, color='#DC143C', linestyle='--', 
                   linewidth=2, label='Eficiencia ideal (100%)', alpha=0.7)
        
        plt.xlabel('Número de hilos', fontsize=12, fontweight='bold')
        plt.ylabel('Eficiencia (%)', fontsize=12, fontweight='bold')
        plt.title('Eficiencia de Paralelización', 
                 fontsize=14, fontweight='bold', pad=20)
        plt.legend(fontsize=11)
        plt.grid(True, alpha=0.3)
        plt.xticks(resultados['hilos'])
        plt.ylim(0, 110)
        
        for i, row in resultados.iterrows():
            eff = row['eficiencia'] * 100
            plt.annotate(f'{eff:.1f}%', 
                        (row['hilos'], eff),
                        textcoords="offset points", 
                        xytext=(0,10), ha='center', fontsize=9)
        
        plt.tight_layout()
        plt.savefig('graficas/4_eficiencia.png', dpi=300, bbox_inches='tight')
        plt.close()
        print("✓ Guardada: graficas/4_eficiencia.png")
    except Exception as e:
        print(f"✗ Error: {e}")

def grafica_tiempos_ejecucion():
    """Gráfica 5: Tiempos de ejecución"""
    print("\n[5/6] Generando gráfica de tiempos de ejecución...")
    
    try:
        resultados = pd.read_csv('resultados_completos.csv')
        
        with open('tiempo_secuencial.txt', 'r') as f:
            tiempo_sec = float(f.read().strip())
        
        plt.figure(figsize=(10, 7))
        
        plt.axhline(y=tiempo_sec, color='#E74C3C', linestyle='--', 
                   linewidth=2, label='Secuencial', alpha=0.8)
        
        plt.plot(resultados['hilos'], resultados['tiempo'], 
                marker='o', markersize=10, linewidth=2.5, 
                color='#3498DB', label='Paralelo')
        
        plt.xlabel('Número de hilos', fontsize=12, fontweight='bold')
        plt.ylabel('Tiempo de ejecución (segundos)', fontsize=12, fontweight='bold')
        plt.title('Comparación de Tiempos de Ejecución', 
                 fontsize=14, fontweight='bold', pad=20)
        plt.legend(fontsize=11)
        plt.grid(True, alpha=0.3)
        plt.xticks(resultados['hilos'])
        
        for i, row in resultados.iterrows():
            plt.annotate(f'{row["tiempo"]:.3f}s', 
                        (row['hilos'], row['tiempo']),
                        textcoords="offset points", 
                        xytext=(0,-15), ha='center', fontsize=9)
        
        plt.tight_layout()
        plt.savefig('graficas/5_tiempos_ejecucion.png', dpi=300, bbox_inches='tight')
        plt.close()
        print("✓ Guardada: graficas/5_tiempos_ejecucion.png")
    except Exception as e:
        print(f"✗ Error: {e}")

def grafica_comparativa_completa():
    """Gráfica 6: Dashboard completo con 4 subgráficas"""
    print("\n[6/6] Generando dashboard comparativo...")
    
    try:
        resultados = pd.read_csv('resultados_completos.csv')
        datos_sec = pd.read_csv('datos_secuencial.csv')
        
        if 'eficiencia' not in resultados.columns:
            resultados['eficiencia'] = resultados['speedup'] / resultados['hilos']
        
        fig, axes = plt.subplots(2, 2, figsize=(16, 12))
        fig.suptitle('Dashboard de Análisis de Rendimiento - Simulación de Tráfico', 
                    fontsize=16, fontweight='bold', y=0.995)
        
        ax1 = axes[0, 0]
        ax1.plot(resultados['hilos'], resultados['speedup'], 
                marker='o', markersize=8, linewidth=2, color='#006BA6')
        ax1.plot(resultados['hilos'], resultados['hilos'], 
                linestyle='--', linewidth=1.5, color='#DC143C', alpha=0.7)
        ax1.set_xlabel('Número de hilos', fontweight='bold')
        ax1.set_ylabel('Speedup', fontweight='bold')
        ax1.set_title('Speedup vs Hilos', fontweight='bold')
        ax1.grid(True, alpha=0.3)
        ax1.legend(['Real', 'Ideal'], loc='upper left')
        
        ax2 = axes[0, 1]
        eficiencia_pct = resultados['eficiencia'] * 100
        ax2.plot(resultados['hilos'], eficiencia_pct, 
                marker='s', markersize=8, linewidth=2, color='#16A085')
        ax2.axhline(y=100, color='#DC143C', linestyle='--', linewidth=1.5, alpha=0.7)
        ax2.set_xlabel('Número de hilos', fontweight='bold')
        ax2.set_ylabel('Eficiencia (%)', fontweight='bold')
        ax2.set_title('Eficiencia de Paralelización', fontweight='bold')
        ax2.grid(True, alpha=0.3)
        ax2.set_ylim(0, 110)
        
        ax3 = axes[1, 0]
        ventana = 100
        flujo_suavizado = datos_sec['flujo'].rolling(window=ventana).mean()
        ax3.plot(datos_sec['paso'], flujo_suavizado, linewidth=2, color='#A23B72')
        ax3.set_xlabel('Paso de simulación', fontweight='bold')
        ax3.set_ylabel('Flujo (movimientos/paso)', fontweight='bold')
        ax3.set_title('Flujo Promedio de Vehículos', fontweight='bold')
        ax3.grid(True, alpha=0.3)
        
        ax4 = axes[1, 1]
        detenidos_suavizado = datos_sec['detenidos'].rolling(window=ventana).mean()
        ax4.plot(datos_sec['paso'], detenidos_suavizado, linewidth=2, color='#C73E1D')
        ax4.set_xlabel('Paso de simulación', fontweight='bold')
        ax4.set_ylabel('Vehículos detenidos', fontweight='bold')
        ax4.set_title('Evolución de Vehículos Detenidos', fontweight='bold')
        ax4.grid(True, alpha=0.3)
        
        plt.tight_layout()
        plt.savefig('graficas/6_dashboard_completo.png', dpi=300, bbox_inches='tight')
        plt.close()
        print("✓ Guardada: graficas/6_dashboard_completo.png")
    except Exception as e:
        print(f"✗ Error: {e}")

def generar_resumen_texto():
    """Generar resumen en texto de los resultados"""
    print("\n[EXTRA] Generando resumen de resultados...")
    
    try:
        resultados = pd.read_csv('resultados_completos.csv')
        
        if 'eficiencia' not in resultados.columns:
            resultados['eficiencia'] = resultados['speedup'] / resultados['hilos']
        
        with open('tiempo_secuencial.txt', 'r') as f:
            tiempo_sec = float(f.read().strip())
        
        with open('resumen_resultados.txt', 'w', encoding='utf-8') as f:
            f.write("=" * 60 + "\n")
            f.write("RESUMEN DE RESULTADOS - SIMULACIÓN DE TRÁFICO URBANO\n")
            f.write("=" * 60 + "\n\n")
            
            f.write(f"Tiempo secuencial: {tiempo_sec:.6f} segundos\n\n")
            
            f.write("RESULTADOS PARALELOS:\n")
            f.write("-" * 60 + "\n")
            f.write(f"{'Hilos':>8} {'Tiempo (s)':>12} {'Speedup':>10} {'Eficiencia':>12}\n")
            f.write("-" * 60 + "\n")
            
            for _, row in resultados.iterrows():
                eff = row['eficiencia'] * 100
                f.write(f"{int(row['hilos']):>8} {row['tiempo']:>12.6f} "
                       f"{row['speedup']:>10.4f} {eff:>11.2f}%\n")
            
            f.write("\n" + "=" * 60 + "\n")
            f.write("MEJOR CONFIGURACIÓN:\n")
            mejor = resultados.loc[resultados['speedup'].idxmax()]
            f.write(f"  Hilos: {int(mejor['hilos'])}\n")
            f.write(f"  Speedup: {mejor['speedup']:.4f}x\n")
            f.write(f"  Eficiencia: {mejor['eficiencia']*100:.2f}%\n")
            f.write(f"  Tiempo: {mejor['tiempo']:.6f} segundos\n")
            f.write("=" * 60 + "\n")
        
        print("✓ Guardado: resumen_resultados.txt")
    except Exception as e:
        print(f"✗ Error: {e}")

def main():
    """Función principal"""
    print("\n" + "=" * 60)
    print("  GENERADOR DE GRÁFICAS - SIMULACIÓN DE TRÁFICO")
    print("=" * 60)
    
    crear_directorio_graficas()
    
    grafica_flujo_tiempo()
    grafica_vehiculos_detenidos()
    grafica_speedup()
    grafica_eficiencia()
    grafica_tiempos_ejecucion()
    grafica_comparativa_completa()
    generar_resumen_texto()
    
    print("\n" + "=" * 60)
    print("  ✓ TODAS LAS GRÁFICAS GENERADAS EXITOSAMENTE")
    print("=" * 60)
    print("\nArchivos creados en la carpeta 'graficas/':")
    print("  1. 1_flujo_vs_tiempo.png")
    print("  2. 2_vehiculos_detenidos.png")
    print("  3. 3_speedup.png")
    print("  4. 4_eficiencia.png")
    print("  5. 5_tiempos_ejecucion.png")
    print("  6. 6_dashboard_completo.png")
    print("\nArchivo adicional:")
    print("  - resumen_resultados.txt")
    print("\n" + "=" * 60 + "\n")

if __name__ == "__main__":
    main()