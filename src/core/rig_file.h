#ifndef RIG_FILE_H
#define RIG_FILE_H

/*
 * Blobset Tools. Written by Wouldubeinta
 * Copyright (C) 2026 Wouldy Mods.
 *
 * This program is free software; you can redistribute it and/or
 * modify it under the terms of the GNU General Public License
 * as published by the Free Software Foundation; either version 3
 * of the License, or (at your option) any later version.
 */

#include <QByteArray>
#include <QList>
#include <QString>

/// The BigAnt games' character rig ("rigs/player_male.rig" in Rugby League 26 and Rugby 25, "rigs/cricket_male.rig" in
/// Rugby League Live 4): the skeleton the skinned models' joint indices point into.
///   0x00 u32 magic 0x12345678, u32 1, u32 8, u32 joint count, then 100 bytes per joint, parents before children:
///     RL26:  char name[32], float[16] bind pose relative to the parent, i16 parent (-1 = root), u16 flags
///     RLL4:  char name[32], i32 parent, float[16] bind pose
///   The matrices are row vector (translation in the last row); a parent that isn't before the joint (RLL4's root
///   names itself) makes it a root. The layout is told by which one reads as affine matrices.
class RigFile {
public:
    struct Joint {
        QString name;
        int parent = -1;
        float local[16] = {1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1};
    };
    QList<Joint> joints;

    static bool isRig(const QByteArray& data);
    bool parse(const QByteArray& data, QString* error = nullptr);
};

#endif // RIG_FILE_H
