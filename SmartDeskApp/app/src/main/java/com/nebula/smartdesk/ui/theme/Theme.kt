package com.nebula.smartdesk.ui.theme

import androidx.compose.material3.MaterialTheme
import androidx.compose.material3.Typography
import androidx.compose.material3.darkColorScheme
import androidx.compose.runtime.Composable
import androidx.compose.ui.graphics.Color
import androidx.compose.ui.text.TextStyle
import androidx.compose.ui.text.font.FontWeight
import androidx.compose.ui.unit.sp

// Renk paleti
val Arkaplan = Color(0xFF0B0F1A)
val Yuzey = Color(0xFF141A2B)
val Yuzey2 = Color(0xFF1C2338)
val Cizgi = Color(0xFF262F4A)
val MetinAna = Color(0xFFF1F4FF)
val MetinIkinci = Color(0xFF8C96B8)

val Mor = Color(0xFF8B5CF6)
val Indigo = Color(0xFF6366F1)
val Mavi = Color(0xFF3B82F6)
val Turkuaz = Color(0xFF2DD4BF)
val Yesil = Color(0xFF22C55E)
val Amber = Color(0xFFF59E0B)
val Turuncu = Color(0xFFFB923C)
val Kirmizi = Color(0xFFF43F5E)
val Pembe = Color(0xFFEC4899)
val Gri = Color(0xFF64748B)

/** Her mod için gradyan renk çifti */
fun modRenkleri(mod: String): Pair<Color, Color> = when (mod) {
    "CALISMA" -> Mor to Mavi
    "MOLA" -> Turkuaz to Yesil
    "DURAKLADI" -> Amber to Turuncu
    else -> Color(0xFF475569) to Color(0xFF64748B)
}

private val Renkler = darkColorScheme(
    primary = Mor,
    onPrimary = Color.White,
    secondary = Turkuaz,
    onSecondary = Color(0xFF00201C),
    tertiary = Amber,
    background = Arkaplan,
    onBackground = MetinAna,
    surface = Yuzey,
    onSurface = MetinAna,
    surfaceVariant = Yuzey2,
    onSurfaceVariant = MetinIkinci,
    surfaceContainer = Yuzey,
    surfaceContainerHigh = Yuzey2,
    outline = Cizgi,
    outlineVariant = Cizgi,
    error = Kirmizi,
)

private val Yazi = Typography(
    displayLarge = TextStyle(fontWeight = FontWeight.Bold, fontSize = 60.sp, letterSpacing = (-1.5).sp),
    headlineMedium = TextStyle(fontWeight = FontWeight.Bold, fontSize = 26.sp, letterSpacing = (-0.5).sp),
    titleLarge = TextStyle(fontWeight = FontWeight.SemiBold, fontSize = 20.sp),
    titleMedium = TextStyle(fontWeight = FontWeight.SemiBold, fontSize = 16.sp),
    bodyLarge = TextStyle(fontSize = 16.sp),
    bodyMedium = TextStyle(fontSize = 14.sp),
    labelLarge = TextStyle(fontWeight = FontWeight.SemiBold, fontSize = 14.sp),
    labelMedium = TextStyle(fontWeight = FontWeight.Medium, fontSize = 12.sp, letterSpacing = 0.4.sp),
)

@Composable
fun SmartDeskTheme(content: @Composable () -> Unit) {
    MaterialTheme(colorScheme = Renkler, typography = Yazi, content = content)
}
