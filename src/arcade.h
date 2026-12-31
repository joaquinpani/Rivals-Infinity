#pragma once
// Local menu lettering: 6 by 12 cells and a one-cell keyline.
static void arcade(const char *text, int cx, int cy, int scale, DWORD ink, DWORD border, int shear = 0,
                   int sy = 0) {
    if (!sy)
        sy = scale;
    const char *abc = "INFTYREAD?OK";
    static const char *rows[] = {
        "ffffffffffffffffffffffff", "3f3f33333333333333333333", "3f3f3030303c3c3030303030",
        "3f3f0c0c0c0c0c0c0c0c0c0c", "3333333333331e1e0c0c0c0c", "3e3f3333333e3c3633333333",
        "3f3f3030303e3e3030303f3f", "1e3f333333333f3f33333333", "3e3f33333333333333333f3e",
        "1e3f330303070e0c00000c0c", "1e3f33333333333333333f1e", "33333336363c3c3636333333"};
    int start = cx - ((int)strlen(text) * 7 - 1) * scale / 2, outline = max(2, scale / 2);
    for (int pass = 0; pass < 3; pass++)
        for (int j = 0; text[j]; j++) {
            auto idx = strchr(abc, text[j]);
            if (!idx)
                continue;
            auto code = rows[idx - abc];
            for (int r = 0; r < 12; r++) {
                char row[3] = {code[2 * r], code[2 * r + 1], 0};
                unsigned v = strtol(row, nullptr, 16);
                if (*idx == 'I')
                    v = (r < 2 || r >= 10) ? 63 : 12;
                for (int k = 0; k < 6; k++)
                    if (v & (32 >> k)) {
                        int x = start + (7 * j + k) * scale + (11 - r) * shear, y = cy + (r - 6) * sy;
                        if (pass == 0)
                            box(x - outline, y - outline + sy, scale + 2 * outline, sy + 2 * outline,
                                0x080712);
                        if (pass == 1)
                            box(x - outline, y - outline, scale + 2 * outline, sy + 2 * outline, border);
                        if (pass == 2)
                            box(x, y, scale, sy, ink);
                    }
            }
        }
}
