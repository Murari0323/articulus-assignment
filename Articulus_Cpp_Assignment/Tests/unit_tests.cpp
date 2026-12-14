#include "../Common/CoordinateMapper.h"
#include "../Common/GeometryUtils.h"
#include "../Common/GridModel.h"
#include "../Problem1_CircleRasterization/CircleRasterizer.h"
#include "../Problem2_BestFitCircle/CircleFitter.h"
#include "../ExtraCredit_BestFitEllipse/EllipseFitter.h"

#include <cmath>
#include <iostream>
#include <set>
#include <utility>
#include <vector>

namespace
{
    int g_passed = 0;
    int g_failed = 0;

    void check(bool condition, const char* name)
    {
        if (condition) {
            ++g_passed;
            std::cout << "[PASS] " << name << std::endl;
        } else {
            ++g_failed;
            std::cout << "[FAIL] " << name << std::endl;
        }
    }

    bool near(double a, double b, double tol = 1e-4)
    {
        return std::fabs(a - b) <= tol;
    }

    void testCoordinateMapperAndGrid()
    {
        CoordinateMapper mapper(20, 20, 400, 400);
        check(near(mapper.getCellSize(), 20.0), "CoordinateMapper 400x400 cellSize == 20");

        const Geometry::Point2D p0 = mapper.gridToCanvas(Geometry::Point2D(0.0, 0.0));
        const Geometry::Point2D p19 = mapper.gridToCanvas(Geometry::Point2D(19.0, 19.0));
        check(near(p0.x, 10.0) && near(p0.y, 10.0), "CoordinateMapper (0,0) -> (10,10)");
        check(near(p19.x, 390.0) && near(p19.y, 390.0), "CoordinateMapper (19,19) -> (390,390)");

        const Geometry::Point2D orig(7.35, 12.82);
        const Geometry::Point2D back = mapper.canvasToGrid(mapper.gridToCanvas(orig));
        check(near(back.x, orig.x, 1e-9) && near(back.y, orig.y, 1e-9),
              "CoordinateMapper sub-grid round-trip");

        // Non-square resize preserves 1:1 aspect ratio
        mapper.updateCanvasSize(800, 400);
        check(near(mapper.getCellSize(), 20.0), "CoordinateMapper 800x400 preserves cellSize");

        GridModel grid(20, 20);
        check(grid.getTotalPoints() == 400 && grid.getSelectedCount() == 0,
              "GridModel initializes 400 unselected points");

        const GridIndex hit = grid.findNearestPoint(Geometry::Point2D(5.2, 7.1));
        check(hit.isValid() && hit.col == 5 && hit.row == 7,
              "GridModel O(1) hit-test selects nearest point");

        const GridIndex miss = grid.findNearestPoint(Geometry::Point2D(5.5, 7.5));
        check(!miss.isValid(), "GridModel rejects click equidistant between 4 points");

        grid.toggleSelected(5, 7);
        check(grid.isSelected(5, 7) && grid.getSelectedCount() == 1, "GridModel toggle on");
        grid.toggleSelected(5, 7);
        check(!grid.isSelected(5, 7) && grid.getSelectedCount() == 0, "GridModel toggle off");
    }

    void testCircleRasterizer()
    {
        // Verify O(r) scanline algorithm matches brute-force O(N^2) reference exactly
        const Geometry::Circle2D cases[] = {
            Geometry::Circle2D(Geometry::Point2D(12.35, 8.62), 6.2),
            Geometry::Circle2D(Geometry::Point2D(9.5, 9.5), 4.0),
            Geometry::Circle2D(Geometry::Point2D(2.1, 1.8), 3.7),
            Geometry::Circle2D(Geometry::Point2D(18.7, 17.9), 5.4),
            Geometry::Circle2D(Geometry::Point2D(10.0, 10.0), 0.7)
        };

        bool allMatch = true;
        bool boundsExact = true;
        for (std::size_t idx = 0; idx < 5; ++idx) {
            const CircleRasterizationResult res = CircleRasterizer::rasterize(cases[idx], 20, 20);
            std::set<std::pair<int, int> > fastSet;
            for (std::size_t i = 0; i < res.selectedPoints.size(); ++i) {
                fastSet.insert(std::make_pair(res.selectedPoints[i].col, res.selectedPoints[i].row));
            }

            std::set<std::pair<int, int> > bruteSet;
            double minD = 1e9, maxD = 0.0;
            for (int r = 0; r < 20; ++r) {
                for (int c = 0; c < 20; ++c) {
                    const double d = Geometry::distance(
                        Geometry::Point2D(static_cast<double>(c), static_cast<double>(r)),
                        cases[idx].center);
                    if (std::fabs(d - cases[idx].radius) <= 0.5 + 1e-9) {
                        bruteSet.insert(std::make_pair(c, r));
                        if (d < minD) minD = d;
                        if (d > maxD) maxD = d;
                    }
                }
            }

            if (fastSet != bruteSet) {
                allMatch = false;
            }
            if (!bruteSet.empty() && (!near(res.innerCircle.radius, minD, 1e-9) ||
                                      !near(res.outerCircle.radius, maxD, 1e-9))) {
                boundsExact = false;
            }
        }
        check(allMatch, "CircleRasterizer O(r) scanline matches O(N^2) brute-force exactly");
        check(boundsExact, "CircleRasterizer inner/outer radii equal min/max selected distances");

        // Zero-radius safety
        const CircleRasterizationResult zeroRes = CircleRasterizer::rasterize(
            Geometry::Circle2D(Geometry::Point2D(10.0, 10.0), 0.0), 20, 20);
        check(!zeroRes.valid, "CircleRasterizer safely rejects zero radius");

        // Tiny circle between 4 lattice points uses fallback cleanly
        const CircleRasterizationResult tinyRes = CircleRasterizer::rasterize(
            Geometry::Circle2D(Geometry::Point2D(9.5, 9.5), 0.1), 20, 20);
        check(tinyRes.valid && tinyRes.selectedPoints.size() == 4,
              "CircleRasterizer tiny between-cell circle selects 4 symmetric corners");
    }

    void testCircleFitter()
    {
        // Invalid inputs
        check(!CircleFitter::fit(std::vector<Geometry::Point2D>()).valid,
              "CircleFitter rejects 0 points");

        std::vector<Geometry::Point2D> twoPts;
        twoPts.push_back(Geometry::Point2D(1.0, 2.0));
        twoPts.push_back(Geometry::Point2D(5.0, 6.0));
        check(!CircleFitter::fit(twoPts).valid, "CircleFitter rejects 2 points");

        std::vector<Geometry::Point2D> collinear;
        collinear.push_back(Geometry::Point2D(1.0, 1.0));
        collinear.push_back(Geometry::Point2D(5.0, 5.0));
        collinear.push_back(Geometry::Point2D(9.0, 9.0));
        check(!CircleFitter::fit(collinear).valid, "CircleFitter rejects collinear points");

        // Exact circle recovery (partial arc)
        std::vector<Geometry::Point2D> arcPts;
        const double trueCx = 10.4, trueCy = 8.7, trueR = 5.3;
        for (int i = 0; i < 8; ++i) {
            const double ang = 0.2 + 0.3 * static_cast<double>(i);
            arcPts.push_back(Geometry::Point2D(
                trueCx + trueR * std::cos(ang),
                trueCy + trueR * std::sin(ang)));
        }
        const CircleFitResult arcFit = CircleFitter::fit(arcPts);
        check(arcFit.valid &&
              near(arcFit.circle.center.x, trueCx, 1e-4) &&
              near(arcFit.circle.center.y, trueCy, 1e-4) &&
              near(arcFit.circle.radius, trueR, 1e-4),
              "CircleFitter recovers exact partial arc circle");

        // Duplicate points handling
        arcPts.push_back(arcPts[0]);
        arcPts.push_back(arcPts[1]);
        const CircleFitResult dupFit = CircleFitter::fit(arcPts);
        check(dupFit.valid && near(dupFit.circle.radius, trueR, 1e-4),
              "CircleFitter handles duplicate points cleanly");
    }

    void testEllipseFitter()
    {
        // Invalid inputs
        std::vector<Geometry::Point2D> fourPts;
        fourPts.push_back(Geometry::Point2D(0.0, 0.0));
        fourPts.push_back(Geometry::Point2D(4.0, 0.0));
        fourPts.push_back(Geometry::Point2D(4.0, 2.0));
        fourPts.push_back(Geometry::Point2D(0.0, 2.0));
        check(!EllipseFitter::fit(fourPts).valid, "EllipseFitter rejects < 5 points");

        std::vector<Geometry::Point2D> collinear5;
        for (int i = 0; i < 5; ++i) {
            collinear5.push_back(Geometry::Point2D(static_cast<double>(i), 2.0 * static_cast<double>(i)));
        }
        check(!EllipseFitter::fit(collinear5).valid, "EllipseFitter rejects 5 collinear points");

        // Rotated ellipse recovery
        const double cx = 9.5, cy = 10.2, a = 6.5, b = 3.2;
        const double theta = 32.0 * Geometry::PI / 180.0;
        const double cosT = std::cos(theta), sinT = std::sin(theta);

        std::vector<Geometry::Point2D> ellPts;
        for (int i = 0; i < 16; ++i) {
            const double t = 2.0 * Geometry::PI * static_cast<double>(i) / 16.0;
            const double lx = a * std::cos(t);
            const double ly = b * std::sin(t);
            ellPts.push_back(Geometry::Point2D(
                cx + lx * cosT - ly * sinT,
                cy + lx * sinT + ly * cosT));
        }

        const EllipseFitResult ellFit = EllipseFitter::fit(ellPts);
        check(ellFit.valid &&
              near(ellFit.ellipse.center.x, cx, 1e-4) &&
              near(ellFit.ellipse.center.y, cy, 1e-4) &&
              near(ellFit.ellipse.semiAxisX, a, 1e-4) &&
              near(ellFit.ellipse.semiAxisY, b, 1e-4) &&
              near(ellFit.ellipse.angleRadians, theta, 1e-4),
              "EllipseFitter recovers exact rotated ellipse");
    }
}

int main()
{
    testCoordinateMapperAndGrid();
    testCircleRasterizer();
    testCircleFitter();
    testEllipseFitter();

    std::cout << "\nSummary: " << g_passed << " passed, " << g_failed << " failed." << std::endl;
    return (g_failed == 0) ? 0 : 1;
}
