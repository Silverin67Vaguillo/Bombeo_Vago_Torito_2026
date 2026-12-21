// Archivo: ProgressAnimatorController.kt
package com.example.pbombas

import android.animation.ValueAnimator
import android.view.animation.AccelerateDecelerateInterpolator
import android.widget.ProgressBar
import android.widget.TextView
import androidx.interpolator.view.animation.FastOutSlowInInterpolator

/**
 * Controla la animación suave y la actualización de texto de un ProgressBar.
 * @param progressBar La barra de progreso a controlar.
 * @param textView El TextView para mostrar el valor y la dirección.
 * @param windowSize El tamaño de la ventana para el filtro de media móvil.
 * @param animationDuration La duración de la animación en milisegundos.
 */
class ProgressAnimatorController(
    private val progressBar: ProgressBar,
    private val textView: TextView,
    private val windowSize: Int = 8,
    private val animationDuration: Long = 500
) {
    private val filter = MovingAverageFilter(windowSize)
    private var animator: ValueAnimator? = null
    private var lastProgress = 0
    private var lastArrow = ""

    /**
     * Actualiza el progreso de la barra y el texto con el nuevo valor.
     * @param newValue El nuevo valor a mostrar.
     */
    fun updateProgress(newValue: Int) {
        val filteredValue = filter.getFilteredValue(newValue)

        if (filteredValue > lastProgress) {
            lastArrow = " ▲"
        } else if (filteredValue < lastProgress) {
            lastArrow = " ▼"
        }

        animator?.cancel()

        animator = ValueAnimator.ofInt(progressBar.progress, filteredValue).apply {
            duration = animationDuration
            interpolator = AccelerateDecelerateInterpolator()
            addUpdateListener { anim ->
                val animatedValue = anim.animatedValue as Int
                progressBar.progress = animatedValue
                textView.text = "$animatedValue%$lastArrow"
            }
            start()
        }
        lastProgress = filteredValue
    }
}