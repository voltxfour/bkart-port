package com.ps2port.app;

import android.content.Context;
import java.io.BufferedReader;
import java.io.File;
import java.io.FileReader;
import java.io.IOException;
import java.io.InputStream;
import java.io.InputStreamReader;
import java.util.ArrayList;
import java.util.List;

public class ObjPointCloudLoader {
    public static String lastStatus = "INIT";

    public static class PointCloud {
        public final String sourceName;
        public final int totalVertices;
        public final float[] xyz;
        public final float minX, minY, minZ;
        public final float maxX, maxY, maxZ;

        public PointCloud(
                String sourceName,
                int totalVertices,
                float[] xyz,
                float minX, float minY, float minZ,
                float maxX, float maxY, float maxZ
        ) {
            this.sourceName = sourceName;
            this.totalVertices = totalVertices;
            this.xyz = xyz;
            this.minX = minX;
            this.minY = minY;
            this.minZ = minZ;
            this.maxX = maxX;
            this.maxY = maxY;
            this.maxZ = maxZ;
        }

        public int getPointCount() {
            return xyz.length / 3;
        }
    }

    public static PointCloud load(Context context, String assetRelPath, int maxPoints) {
        String[] candidates = {
            assetRelPath,
            "bomberman/rec14_sub07_t0.obj",
            "bomberman/rec14_sub07_stride144_t0.obj",
            "bomberman/rec14_sub07_t2.obj",
            "bomberman/rec13_sub07_world_pts.obj",
            "rec14_sub07_t0.obj"
        };

        for (String cand : candidates) {
            if (cand == null || cand.isEmpty()) continue;
            String cleanAsset = cand.startsWith("/") ? cand.substring(1) : cand;
            String baseName = new File(cleanAsset).getName();
            File sdcardFile = new File("/sdcard/Download/bomberman_preview", baseName);

            List<Float> raw = new ArrayList<>();
            int totalV = 0;
            String usedSource = null;

            try {
                if (sdcardFile.exists() && sdcardFile.isFile()) {
                    usedSource = sdcardFile.getAbsolutePath();
                    try (BufferedReader br = new BufferedReader(new FileReader(sdcardFile), 8192)) {
                        totalV = parseVertices(br, raw);
                    }
                } else if (context != null) {
                    usedSource = "assets/" + cleanAsset;
                    try (InputStream is = context.getAssets().open(cleanAsset);
                         BufferedReader br = new BufferedReader(new InputStreamReader(is), 8192)) {
                        totalV = parseVertices(br, raw);
                    }
                }
            } catch (IOException ioe) {
                lastStatus = "IO:" + baseName + ":" + ioe.getClass().getSimpleName();
                continue;
            }

            int pointCount = raw.size() / 3;
            if (pointCount == 0 || usedSource == null) {
                lastStatus = "EMPTY:" + baseName;
                continue;
            }

            int step = 1;
            if (maxPoints > 0 && pointCount > maxPoints) {
                step = (int) Math.ceil((double) pointCount / (double) maxPoints);
            }

            List<Float> sampled = new ArrayList<>(Math.min(pointCount, maxPoints > 0 ? maxPoints : pointCount) * 3);
            float minX = Float.POSITIVE_INFINITY, minY = Float.POSITIVE_INFINITY, minZ = Float.POSITIVE_INFINITY;
            float maxX = Float.NEGATIVE_INFINITY, maxY = Float.NEGATIVE_INFINITY, maxZ = Float.NEGATIVE_INFINITY;

            for (int i = 0; i < pointCount; i += step) {
                float x = raw.get(i * 3);
                float y = raw.get(i * 3 + 1);
                float z = raw.get(i * 3 + 2);

                if (Float.isNaN(x) || Float.isNaN(y) || Float.isNaN(z)
                        || Float.isInfinite(x) || Float.isInfinite(y) || Float.isInfinite(z)) {
                    continue;
                }

                sampled.add(x);
                sampled.add(y);
                sampled.add(z);

                if (x < minX) minX = x;
                if (y < minY) minY = y;
                if (z < minZ) minZ = z;
                if (x > maxX) maxX = x;
                if (y > maxY) maxY = y;
                if (z > maxZ) maxZ = z;
            }

            if (sampled.isEmpty()) {
                lastStatus = "NAN:" + baseName;
                continue;
            }

            float[] arr = new float[sampled.size()];
            for (int i = 0; i < sampled.size(); i++) {
                arr[i] = sampled.get(i);
            }

            lastStatus = "OK:" + baseName;
            return new PointCloud(usedSource, totalV, arr, minX, minY, minZ, maxX, maxY, maxZ);
        }

        if ("INIT".equals(lastStatus)) {
            lastStatus = "NOT_FOUND";
        }
        return null;
    }

    private static int parseVertices(BufferedReader br, List<Float> out) throws IOException {
        int vCount = 0;
        String line;
        while ((line = br.readLine()) != null) {
            String s = line.trim();
            if (!s.startsWith("v") || s.startsWith("vt") || s.startsWith("vn") || s.startsWith("vp")) {
                continue;
            }
            String rest = s.substring(1).trim();
            String[] parts = rest.split("\\s+");
            if (parts.length >= 3) {
                try {
                    float x = Float.parseFloat(parts[0]);
                    float y = Float.parseFloat(parts[1]);
                    float z = Float.parseFloat(parts[2]);
                    out.add(x);
                    out.add(y);
                    out.add(z);
                    vCount++;
                } catch (NumberFormatException ignored) {
                }
            }
        }
        return vCount;
    }
}
