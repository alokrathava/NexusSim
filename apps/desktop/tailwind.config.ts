import type { Config } from 'tailwindcss'

export default {
  content: ['./index.html', './src/**/*.{ts,tsx}'],
  theme: {
    extend: {
      colors: {
        nx: {
          bg:          '#0E1117',
          'bg-2':      '#151A23',
          panel:       '#111827',
          'panel-hov': '#1B2430',
          border:      '#263241',
          text:        '#E5E7EB',
          'text-2':    '#9CA3AF',
          muted:       '#6B7280',
          blue:        '#38BDF8',
          success:     '#22C55E',
          warning:     '#F59E0B',
          error:       '#EF4444',
          info:        '#60A5FA',
        },
      },
      fontFamily: {
        sans: ['Inter', 'system-ui', 'sans-serif'],
        mono: ['JetBrains Mono', 'monospace'],
      },
      fontSize: {
        '2xs': '0.65rem',
        xs:    '0.72rem',
        sm:    '0.8rem',
      },
    },
  },
  plugins: [],
} satisfies Config
