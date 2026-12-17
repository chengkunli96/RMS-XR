using System.Collections;
using System.Collections.Generic;
using UnityEngine;

using Microsoft.MixedReality.Toolkit.Input;
using Microsoft.MixedReality.Toolkit.Utilities;
using Microsoft.MixedReality.Toolkit.UI;

public class PointCloudController : MonoBehaviour
{
    public Transform transformReference;

    Vector3 originPositionThis;
    Vector3 originAngleThis;

    Vector3 originPositionReference;
    Vector3 originAngleReference;

    public int a;
    public int b;

    // Start is called before the first frame update
    void Start()
    {
        originPositionThis = this.transform.position;
        originAngleThis = this.transform.eulerAngles;

        originPositionReference = transformReference.position;
        originAngleReference = transformReference.eulerAngles;

        a = 0;
        b = 255;
    }

    // Update is called once per frame
    void Update()
    {

    }

    public void UpdateTransform()
    {
        this.transform.position = originPositionThis + (transformReference.position - originPositionReference);
        this.transform.rotation = transformReference.rotation;

        this.transform.RotateAround(transformReference.position, Vector3.up, transformReference.eulerAngles.y - originAngleReference.y);
        this.transform.rotation = Quaternion.Euler(originAngleThis - originAngleReference + transformReference.eulerAngles);
    }


    public void buttontest(Interactable x)
    {
        a += 1;
        b = x.CurrentDimension;
        x.SetDimensionIndex(0);
    }

    public void buttontest2(Interactable x)
    {
        a += 1;
        b = x.CurrentDimension;
    }
}
