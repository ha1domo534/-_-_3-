.pragma library

// Перевод символов русской раскладки ЙЦУКЕН в латинские по положению клавиш.
// Нужен для полей логина и пароля: в них допустима только латиница, а X-сервер
// (XQuartz, VcXsrv) может остаться в русской раскладке.
const lower = {
    "й": "q", "ц": "w", "у": "e", "к": "r", "е": "t", "н": "y", "г": "u", "ш": "i", "щ": "o", "з": "p",
    "х": "[", "ъ": "]", "ф": "a", "ы": "s", "в": "d", "а": "f", "п": "g", "р": "h", "о": "j", "л": "k",
    "д": "l", "ж": ";", "э": "'", "я": "z", "ч": "x", "с": "c", "м": "v", "и": "b", "т": "n", "ь": "m",
    "б": ",", "ю": ".", "ё": "`"
}

function toLatinKeys(text) {
    let result = ""
    for (const ch of text) {
        const low = ch.toLowerCase()
        const mapped = lower[low]
        if (mapped === undefined) {
            result += ch
        } else if (ch !== low && /[a-z]/.test(mapped)) {
            result += mapped.toUpperCase()
        } else {
            result += mapped
        }
    }
    return result
}

// Логин: латиница по положению клавиш, нижний регистр, только разрешённые символы.
function toLogin(text) {
    return toLatinKeys(text).toLowerCase().replace(/[^a-z0-9_.]/g, "")
}

function containsCyrillic(text) {
    return /[А-Яа-яЁё]/.test(text)
}
