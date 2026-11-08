export type Tone = 'sun' | 'water' | 'leaf' | 'sim' | 'danger' | 'muted';
export interface IconProps { name: string; size?: number; className?: string }
export interface StatusChipProps { state?: 'ok' | 'watering' | 'alarm' | 'sim' | 'offline'; children?: React.ReactNode }
export interface ButtonProps { variant?: 'primary' | 'secondary' | 'danger'; icon?: string; block?: boolean; disabled?: boolean; onClick?: () => void; children: React.ReactNode }
export interface MetricTileProps { label: string; value: string; caption?: string; icon?: string; tone?: Tone }
export interface AlertBannerProps { kind?: 'danger' | 'warning'; title: string; children: React.ReactNode }
export interface MoistureCardProps { value: number; threshold?: number; note?: string; noteTone?: Tone; raw?: string; tone?: Tone; label?: string }
export interface TrendCardProps { series: number[]; threshold?: number; waterAt?: number[]; night?: [number, number]; muted?: boolean; title?: string; min?: number; max?: number }
export interface NavBarProps { active?: 'status' | 'history' | 'settings' }
export interface SettingsGroupProps { title?: string; children: React.ReactNode }
export interface SettingsRowProps { label: string; caption?: string; value?: string; valueTone?: Tone; chevron?: boolean; onClick?: () => void }
export interface SegmentedControlProps { options: string[]; value?: string; tone?: 'sim'; label?: string; onChange?: (v: string) => void }
export interface SwitchProps { checked?: boolean; tone?: 'sim'; label: string; onChange?: (on: boolean) => void }
export interface SliderProps { min?: number; max?: number; value?: number; tone?: 'sim'; label: string; onChange?: (e: Event) => void }
export interface NumberFieldProps { label: string; value?: string; unit?: string; helper?: string; error?: string; id?: string }
