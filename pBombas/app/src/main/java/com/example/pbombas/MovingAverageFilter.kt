// Archivo: MovingAverageFilter.kt
package com.example.pbombas

import java.util.ArrayDeque

/**
 * Filtra valores para suavizar las variaciones bruscas usando una media móvil.
 * @param windowSize El número de lecturas a promediar.
 */
class MovingAverageFilter(private val windowSize: Int) {
    private val readings = ArrayDeque<Int>(windowSize)

    /**
     * Calcula y devuelve el valor filtrado.
     * @param newValue El nuevo valor a agregar al filtro.
     * @return El promedio de los últimos 'windowSize' valores.
     */
    fun getFilteredValue(newValue: Int): Int {
        readings.add(newValue)

        if (readings.size > windowSize) {
            readings.removeFirst()
        }

        return readings.average().toInt()
    }
}