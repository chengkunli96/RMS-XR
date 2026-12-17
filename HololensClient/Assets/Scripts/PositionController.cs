using System.Collections;
using System.Collections.Generic;
using UnityEngine;

public class PositionController : MonoBehaviour
{
    public Transform transformReference;

    Vector3 originPositionThis;
    Vector3 originAngleThis;

    Vector3 originPositionReference;
    Vector3 originAngleReference;

    // Start is called before the first frame update
    private void Awake()
    {
    }

    void Start()
    {
        originPositionThis = this.transform.position;
        originAngleThis = this.transform.eulerAngles;

        originPositionReference = transformReference.position;
        originAngleReference = transformReference.eulerAngles;

        this.gameObject.SetActive(false);
;    }

    // Update is called once per frame
    void Update()
    {
    }

    public void Enable()
    {
        this.gameObject.SetActive(true);

        this.transform.position = originPositionThis + (transformReference.position- originPositionReference);
        this.transform.rotation = transformReference.rotation;

        this.transform.RotateAround(transformReference.position, Vector3.up, transformReference.eulerAngles.y - originAngleReference.y);
        this.transform.rotation = Quaternion.Euler(originAngleThis - originAngleReference + transformReference.eulerAngles);
        this.transform.eulerAngles = new Vector3(0, this.transform.eulerAngles.y, 0);
    }
}
